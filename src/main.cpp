#include "paaikkuna.h"
#include "versio.h"

#include <QApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Attic Workshop"));
    QApplication::setApplicationName(QStringLiteral("Ullakko"));
    QApplication::setApplicationVersion(QStringLiteral(ULLAKKO_VERSIO));
    // Yksi selkeä vaalea ulkoasu, kunnes teemat tulevat (docs/suunnitelma.md).
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setPalette(QApplication::style()->standardPalette());

    Paaikkuna w;
    w.show();
    const QStringList argumentit = QApplication::arguments();
    QString kansio = argumentit.size() > 1 ? argumentit.at(1) : QSettings().value(QStringLiteral("folder")).toString();
    if (kansio.isEmpty())
        kansio = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    w.kayLapi(kansio);
    return app.exec();
}
