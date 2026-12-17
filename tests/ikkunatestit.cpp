// Pääikkunan testit: oikein-merkintä, käsittelytila, säilyvyys.
#include "paaikkuna.h"
#include "rivi.h"
#include <QTimer>
#include <QSettings>
#include <QListWidget>
#include <QDialog>
#include "teemat.h"
#include "moduulit.h"
#include <QAction>
#include <QDesktopServices>
#include <QUrlQuery>

#include <QApplication>

#include <QFile>
#include <QLabel>
#include <QListView>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// Sieppaa QDesktopServices::openUrl-kutsun testissä.
class Sieppari : public QObject {
    Q_OBJECT
public:
    QUrl osoite;
public slots:
    void avaa(const QUrl &u) { osoite = u; }
};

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

    void paatoksetJaKumous()
    {
        // ? ja Del merkitsevät, valinta siirtyy seuraavaan; X siirtää; Ctrl+Z palauttaa.
        QTemporaryDir lahde, kohde;
        for (const char *n : {"eka.txt", "toka.txt", "kolmas.txt"}) {
            QFile f(lahde.filePath(QString::fromLatin1(n)));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("x");
        }
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/marks.json"));
        Paaikkuna w;
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.kayLapi(lahde.path());
        odota(w);
        QListView *l = lista(w);
        l->setFocus();
        l->setCurrentIndex(l->model()->index(0, 0));
        auto toiminto = [&w](const QKeySequence &k) -> QAction * {
            for (QAction *a : w.findChildren<QAction *>())
                if (a->shortcuts().contains(k))
                    return a;
            return nullptr;
        };
        QVERIFY(toiminto(QKeySequence(QStringLiteral("?"))));
        QVERIFY(!toiminto(QKeySequence(Qt::Key_F1))->shortcuts().contains(QKeySequence(QStringLiteral("?"))));
        const QString eka = l->currentIndex().data().toString();
        toiminto(QKeySequence(QStringLiteral("?")))->trigger();
        QCOMPARE(l->currentIndex().row(), 1);
        // Merkkiryhmä näkyy vasemmassa palkissa.
        auto *ryhmat = w.findChild<QListWidget *>();
        bool loytyi = false;
        for (int i = 0; i < ryhmat->count(); ++i)
            loytyi |= ryhmat->item(i)->text().contains(QStringLiteral("Think about it (1)"));
        QVERIFY(loytyi);
        // Merkki säilyy uudessa ikkunassa.
        {
            Paaikkuna w2;
            w2.kayLapi(lahde.path());
            odota(w2);
            QVERIFY(w2.findChild<QLabel *>()->text().contains(QStringLiteral("Marked: 1 ?")));
        }
        // Siirto: kohde suoraan (M-ikkuna testataan erikseen), sitten X ilman kysymistä.
        const QString toka = l->currentIndex().data().toString();
        w.merkitse(Merkki::Siirra, kohde.path());
        QCOMPARE(l->currentIndex().row(), 2);
        // X kysyy: peruutus on oletus (Enter peruu).
        QTimer::singleShot(0, &w, [&w] { QTest::keyClick(w.toteutusIkkuna(), Qt::Key_Return); });
        QVERIFY(!w.toteutaMerkit());
        QVERIFY(QFileInfo::exists(lahde.filePath(toka)));
        QVERIFY(w.toteutaMerkit(false));
        QVERIFY(!QFileInfo::exists(lahde.filePath(toka)));
        QVERIFY(QFileInfo::exists(QDir(kohde.path()).filePath(toka)));
        QCOMPARE(l->model()->rowCount(), 2);
        // Ctrl+Z: tiedosto takaisin.
        w.kumoa();
        odota(w);
        QVERIFY(QFileInfo::exists(lahde.filePath(toka)));
        QVERIFY(!QFileInfo::exists(QDir(kohde.path()).filePath(toka)));
        QCOMPARE(l->model()->rowCount(), 3);
        // M-ikkuna: viimeksi käytetty kohde numerolla 1.
        l->setCurrentIndex(l->model()->index(0, 0));
        QSettings().setValue(QStringLiteral("moveTargets"), QStringList{kohde.path()});
        QTimer::singleShot(0, &w, [&w] { QTest::keyClick(w.siirtoIkkuna()->findChild<QListWidget *>(), Qt::Key_1); });
        w.valitseSiirtokohde();
        QVERIFY(w.findChild<QLabel *>()->text().contains(QStringLiteral("to move")));
        Q_UNUSED(eka)
    }

    void verkkohakuModuuli()
    {
        // Pois päältä (oletus): G:tä eikä valikkoriviä ole lainkaan.
        QSettings().remove(QStringLiteral("modules/websearch"));
        Paaikkuna w;
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto gToiminto = [&w]() -> QAction * {
            for (QAction *a : w.findChildren<QAction *>())
                if (a->shortcut() == QKeySequence(Qt::Key_G))
                    return a;
            return nullptr;
        };
        QVERIFY(!gToiminto());
        // Päälle Modules-ikkunasta näppäimistöllä: Space kytkee, Enter hyväksyy.
        QTimer::singleShot(0, &w, [&w] {
            auto *l = w.moduuliValitsin()->findChild<QListWidget *>();
            QTest::keyClick(l, Qt::Key_Space);
            QCOMPARE(l->item(0)->checkState(), Qt::Checked);
            QTest::keyClick(l, Qt::Key_Return);
        });
        w.valitseModuulit();
        QVERIFY(gToiminto());
        QVERIFY(QSettings().value(QStringLiteral("modules/websearch")).toBool());
        // G avaa selaimeen haun valitun tiedoston nimellä (osoite siepataan, selainta ei avata).
        Sieppari s;
        QDesktopServices::setUrlHandler(QStringLiteral("https"), &s, "avaa");
        w.kayLapi(kansio_.path());
        odota(w);
        QListView *l = lista(w);
        l->setFocus();
        l->setCurrentIndex(l->model()->index(0, 0));
        const QString nimi = l->currentIndex().data().toString();
        gToiminto()->trigger();
        QDesktopServices::unsetUrlHandler(QStringLiteral("https"));
        QCOMPARE(s.osoite.host(), QStringLiteral("www.google.com"));
        QVERIFY(QUrlQuery(s.osoite).queryItemValue(QStringLiteral("q"), QUrl::FullyDecoded).endsWith(QStringLiteral(".txt")));
        Q_UNUSED(nimi)
        // Pois päältä: toiminto katoaa heti.
        moduulit::asetaPaalle(QStringLiteral("websearch"), false);
        w.paivitaModuulit();
        QVERIFY(!gToiminto());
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
