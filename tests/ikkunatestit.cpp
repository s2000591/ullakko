// Pääikkunan testit: oikein-merkintä, käsittelytila, säilyvyys.
#include "paaikkuna.h"
#include "rivi.h"
#include <QTimer>
#include <QSettings>
#include <QListWidget>
#include <QDialog>
#include "teemat.h"

#include <QApplication>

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

    void tummaTeemaLuettava()
    {
        // Tumma teema (Windowsin tumma tila): tekstin on oltava vaalea, muuten se katoaa.
        teemat::kayta(QStringLiteral("dark"));
        QVERIFY(varit().teksti.lightness() > 160);
        QVERIFY(varit().himmea.lightness() > 110);
        QVERIFY(varit().valinta.lightness() < 100);
        teemat::kayta(QStringLiteral("light"));
        QVERIFY(varit().teksti.lightness() < 80);
    }

    void teematLuettaviaUllakossa()
    {
        // Ullakon roolit jokaisessa teemassa (WCAG: teksti 4.5:1, merkit ja arvaukset 3:1).
        for (const teemat::Teema &t : teemat::kaikki()) {
            const Varit v = varitTeemasta(t);
            const auto tarkista = [&](const QColor &a, const QColor &b, double min, const char *mika) {
                const double k = teemat::kontrasti(a, b);
                QVERIFY2(k >= min, qPrintable(QStringLiteral("%1 %2: %3").arg(t.id, QLatin1String(mika)).arg(k, 0, 'f', 2)));
            };
            tarkista(v.teksti, t.pohja, 4.5, "text");
            tarkista(v.teksti, v.valinta, 4.5, "text/selection");
            tarkista(v.himmea, t.pohja, 4.0, "secondary");
            tarkista(v.himmea, v.valinta, 3.0, "secondary/selection");
            tarkista(v.kohdistus, t.pohja, 3.0, "focus");
            for (const QColor &c : {v.varma, v.todennakoinen, v.arvaus, v.korjattu})
                tarkista(c, t.pohja, 3.0, "guess");
            tarkista(v.tuntematon, t.pohja, 2.0, "unknown");
        }
        teemat::kayta(QStringLiteral("light"));
    }

    void teemavalitsinNappaimistolla()
    {
        Paaikkuna w;
        w.asetaTeema(QStringLiteral("light"));
        QTimer::singleShot(0, &w, [&w] {
            auto *l = w.teemaValitsin()->findChild<QListWidget *>();
            QTest::keyClick(l, Qt::Key_Down);  // Light -> Dark (esikatselu)
            QVERIFY(QApplication::palette().color(QPalette::Base).lightness() < 60);
            QTest::keyClick(l, Qt::Key_Escape);
        });
        w.valitseTeema();
        QCOMPARE(w.teema(), QStringLiteral("light"));
        QVERIFY(QApplication::palette().color(QPalette::Base).lightness() > 200);
        QTimer::singleShot(0, &w, [&w] {
            auto *l = w.teemaValitsin()->findChild<QListWidget *>();
            for (int i = 0; i < l->count(); ++i)
                if (l->item(i)->data(Qt::UserRole).toString() == QLatin1String("amber"))
                    l->setCurrentRow(i);
            QTest::keyClick(l, Qt::Key_Return);
        });
        w.valitseTeema();
        QCOMPARE(w.teema(), QStringLiteral("amber"));
        QCOMPARE(QSettings().value(QStringLiteral("theme")).toString(), QStringLiteral("amber"));
        Paaikkuna w2;
        QCOMPARE(w2.teema(), QStringLiteral("amber"));
        w2.asetaTeema(QStringLiteral("light"));
    }
};

QTEST_MAIN(Ikkunatestit)
#include "ikkunatestit.moc"
