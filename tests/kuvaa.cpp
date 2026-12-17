// Kehitystyökalu: pääikkuna kuvaksi.  kuvaa <kohde.png> <kansio> [valittava rivi] [kortti]
// Teema: ympäristömuuttuja KUVAA_TEEMA (esim. nord, amber). KUVAA_MERKIT=1: muutama päätösmerkki
// ja pikanäppäinpaneeli näkyviin (v0.6.0).
#include "paaikkuna.h"
#include "moduulit.h"

#include <QApplication>
#include <QListView>
#include <QStyleFactory>
#include <QTest>
#include <QTimer>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QApplication::setOrganizationName(QStringLiteral("Ullakko-kuvaus"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    if (qEnvironmentVariableIsSet("KUVAA_MERKIT"))
        moduulit::asetaPaalle(QStringLiteral("shortcuts"), true);
    Paaikkuna w;
    if (qEnvironmentVariableIsSet("KUVAA_TEEMA"))   // teema kuvaan, esim. KUVAA_TEEMA=nord
        w.asetaTeema(qEnvironmentVariable("KUVAA_TEEMA"));
    w.resize(1280, 780);
    w.show();
    w.kayLapi(QString::fromLocal8Bit(argv[2]));
    const int rivi = argc > 3 ? QString(argv[3]).toInt() : 0;
    auto *ajastin = new QTimer(&w);
    QObject::connect(ajastin, &QTimer::timeout, [&] {
        if (!w.valmis())
            return;
        ajastin->stop();
        QTimer::singleShot(400, [&] {
            QListView *l = nullptr;
            for (auto *x : w.findChildren<QListView *>())
                if (!x->inherits("QListWidget"))
                    l = x;
            // Muutama oikein-merkintä yhteenvetoa varten.
            l->setFocus();
            for (int i = 0; i < 4; ++i)
                QTest::keyClick(l, Qt::Key_Return);
            if (qEnvironmentVariableIsSet("KUVAA_MERKIT")) {
                l->setCurrentIndex(l->model()->index(1, 0));
                w.merkitse(Merkki::Mieti);
                w.merkitse(Merkki::Roskakoriin);
                w.merkitse(Merkki::Siirra, QStringLiteral("D:/Musiikki/Samplet"));
                w.merkitse(Merkki::Arkistoon);
            }
            l->setCurrentIndex(l->model()->index(rivi, 0));
            if (argc > 4)
                QTest::keyClick(l, Qt::Key_R);
            QTimer::singleShot(300, [&] { app.exit(w.grab().save(QString::fromLocal8Bit(argv[1])) ? 0 : 1); });
        });
    });
    ajastin->start(100);
    return app.exec();
}
