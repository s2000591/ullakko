#include "verkkohaku.h"

#include <QUrlQuery>

namespace verkkohaku {

QString hakulause(const Havainto &h)
{
    // Kehittäjän muistiinpano (ullakko.md, 16.12.2026): "mahdollisuus googlata jotain tiedostoa
    // tai esim. jos on exejä, jos ei heti selviä, mikä se ohjelma on". Versiotiedoista tuote ja
    // valmistaja kertovat yleensä enemmän kuin tiedostonimi; nimi mukaan, jos se ei toistu niissä.
    QStringList osat;
    if (!h.tuote.isEmpty())
        osat.append(QStringLiteral("\"%1\"").arg(h.tuote));
    if (!h.valmistaja.isEmpty() && !h.tuote.contains(h.valmistaja, Qt::CaseInsensitive))
        osat.append(h.valmistaja);
    const QString nimi = h.nimi.trimmed();
    bool nimiToistuu = false;
    for (const QString &o : osat)
        nimiToistuu |= o.contains(nimi, Qt::CaseInsensitive);
    if (!nimi.isEmpty() && !nimiToistuu)
        osat.append(nimi);
    return osat.join(u' ');
}

QUrl osoite(const QString &hakulause)
{
    QUrl u(QStringLiteral("https://www.google.com/search"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("q"), QString::fromLatin1(QUrl::toPercentEncoding(hakulause)));
    u.setQuery(q.query(QUrl::FullyEncoded), QUrl::StrictMode);
    return u;
}

} // namespace verkkohaku
