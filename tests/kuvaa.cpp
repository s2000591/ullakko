// Kehitystyökalu: pääikkuna kuvaksi.  kuvaa <kohde.png> <kansio> [valittava rivi]
#include "paaikkuna.h"

#include <QApplication>
#include <QListView>
#include <QStyleFactory>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Ullakko-kuvaus"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setPalette(QApplication::style()->standardPalette());
    Paaikkuna w;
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
            auto *l = w.findChild<QListView *>();
            if (rivi > 0)
                l->setCurrentIndex(l->model()->index(rivi, 0));
            l->setFocus();
            QTimer::singleShot(300, [&] { app.exit(w.grab().save(QString::fromLocal8Bit(argv[1])) ? 0 : 1); });
        });
    });
    ajastin->start(100);
    return app.exec();
}
