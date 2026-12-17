#include "moduulit.h"

#include <QSettings>

namespace moduulit {

const QList<Moduuli> &kaikki()
{
    static const QList<Moduuli> m = {
        {QStringLiteral("websearch"), QStringLiteral("Web search"),
         QStringLiteral("G searches the web for the selected file: name, and for programs the product and company "
                        "from the file's version info. Opens your browser; Ullakko itself sends nothing.")},
        {QStringLiteral("shortcuts"), QStringLiteral("Shortcut panel"),
         QStringLiteral("Shows the most important keys under the details panel.")},
    };
    return m;
}

bool paalla(const QString &id)
{
    return QSettings().value(QStringLiteral("modules/") + id, false).toBool();
}

void asetaPaalle(const QString &id, bool p)
{
    QSettings().setValue(QStringLiteral("modules/") + id, p);
}

} // namespace moduulit
