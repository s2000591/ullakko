// Pääikkunan testit: oikein-merkintä, käsittelytila, säilyvyys.
#include "paaikkuna.h"

#include <QFile>
#include <QLabel>
#include <QListView>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class Ikkunatestit : public QObject {
    Q_OBJECT
    QTemporaryDir kansio_;

    void odota(Paaikkuna &w)
    {
        QTRY_VERIFY_WITH_TIMEOUT(w.valmis(), 10000);
        QTest::qWait(100);   // viimeiset tulokset jonossa
    }
    static QListView *lista(Paaikkuna &w)
    {
        for (auto *l : w.findChildren<QListView *>())
            if (!l->inherits("QListWidget"))
                return l;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);   // ei sotke oikeita asetuksia eikä lokia
        QCoreApplication::setOrganizationName(QStringLiteral("Ullakko-testit"));
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/corrections.jsonl"));
        for (const char *n : {"a.txt", "b.txt", "c.txt"}) {
            QFile f(kansio_.filePath(QString::fromLatin1(n)));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("teksti");
        }
    }

    void oikeinJaKortti()
    {
        Paaikkuna w;
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.kayLapi(kansio_.path());
        odota(w);
        QListView *l = lista(w);
        l->setFocus();
        l->setCurrentIndex(l->model()->index(0, 0));
        const QString eka = l->currentIndex().data().toString();

        // Enter: oikein, valinta siirtyy seuraavaan.
        QTest::keyClick(l, Qt::Key_Return);
        QCOMPARE(l->currentIndex().row(), 1);

        // Käsittelytila: R, nuolet, Esc takaisin.
        auto *pino = w.findChild<QStackedWidget *>();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_R);
        QCOMPARE(pino->currentIndex(), 1);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Right);
        QCOMPARE(l->currentIndex().row(), 2);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Left);
        QCOMPARE(l->currentIndex().row(), 1);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);   // oikein kortissa
        QCOMPARE(l->currentIndex().row(), 2);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
        QCOMPARE(pino->currentIndex(), 0);

        // Uusi läpikäynti: kaksi oikein-merkintää säilyivät lokista.
        Paaikkuna w2;
        w2.kayLapi(kansio_.path());
        odota(w2);
        // Yhteenveto kertoo tarkistetut.
        QVERIFY(w2.findChild<QLabel *>()->text().contains(QStringLiteral("Checked 2 of 3")));
        Q_UNUSED(eka)
    }
};

QTEST_MAIN(Ikkunatestit)
#include "ikkunatestit.moc"
