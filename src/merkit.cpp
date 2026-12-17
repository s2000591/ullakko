#include "merkit.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

QString merkinNimi(Merkki m)
{
    switch (m) {
    case Merkki::Mieti: return QStringLiteral("Think about it");
    case Merkki::Arkistoon: return QStringLiteral("To archive");
    case Merkki::Siirra: return QStringLiteral("To move");
    case Merkki::Roskakoriin: return QStringLiteral("To trash");
    case Merkki::Pida: return QStringLiteral("Keep");
    case Merkki::Ei: break;
    }
    return {};
}

const QList<Merkki> &kaikkiMerkit()
{
    static const QList<Merkki> m{Merkki::Mieti, Merkki::Arkistoon, Merkki::Siirra, Merkki::Roskakoriin, Merkki::Pida};
    return m;
}

namespace {
QString tunnus(Merkki m)
{
    switch (m) {
    case Merkki::Mieti: return QStringLiteral("think");
    case Merkki::Arkistoon: return QStringLiteral("archive");
    case Merkki::Siirra: return QStringLiteral("move");
    case Merkki::Roskakoriin: return QStringLiteral("trash");
    case Merkki::Pida: return QStringLiteral("keep");
    case Merkki::Ei: break;
    }
    return {};
}

Merkki tunnuksesta(const QString &t)
{
    for (Merkki m : kaikkiMerkit())
        if (tunnus(m) == t)
            return m;
    return Merkki::Ei;
}
} // namespace

namespace merkit {

QHash<QString, Merkinta> lataa(const QString &tiedosto)
{
    QHash<QString, Merkinta> r;
    QFile f(tiedosto);
    if (!f.open(QIODevice::ReadOnly))
        return r;
    const QJsonObject juuri = QJsonDocument::fromJson(f.readAll()).object();
    const QJsonObject merkit = juuri.value(QStringLiteral("marks")).toObject();
    for (auto i = merkit.begin(); i != merkit.end(); ++i) {
        const QJsonObject o = i.value().toObject();
        Merkinta m;
        m.merkki = tunnuksesta(o.value(QStringLiteral("mark")).toString());
        m.kohde = o.value(QStringLiteral("target")).toString();
        if (m.merkki != Merkki::Ei)
            r.insert(i.key(), m);
    }
    return r;
}

bool tallenna(const QString &tiedosto, const QHash<QString, Merkinta> &merkinnat)
{
    QJsonObject merkit;
    for (auto i = merkinnat.begin(); i != merkinnat.end(); ++i) {
        if (i->merkki == Merkki::Ei)
            continue;
        QJsonObject o{{QStringLiteral("mark"), tunnus(i->merkki)}};
        if (!i->kohde.isEmpty())
            o.insert(QStringLiteral("target"), i->kohde);
        merkit.insert(i.key(), o);
    }
    QSaveFile f(tiedosto);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("marks"), merkit}}).toJson());
    return f.commit();
}

QString vapaaNimi(const QString &kansio, const QString &nimi)
{
    const QDir d(kansio);
    if (!QFileInfo::exists(d.filePath(nimi)))
        return nimi;
    // "arkisto.tar.gz" → "arkisto (2).tar.gz": pääte ensimmäisestä pisteestä (piilotiedosto ".x" kokonaan nimeä).
    int piste = nimi.indexOf(u'.', 1);
    if (piste < 0)
        piste = int(nimi.size());
    const QString runko = nimi.left(piste), paate = nimi.mid(piste);
    for (int n = 2;; ++n) {
        const QString ehdokas = QStringLiteral("%1 (%2)%3").arg(runko).arg(n).arg(paate);
        if (!QFileInfo::exists(d.filePath(ehdokas)))
            return ehdokas;
    }
}

Toimenpide siirra(const QString &polku, const QString &kohdekansio)
{
    Toimenpide t;
    t.mista = polku;
    const QFileInfo fi(polku);
    if (!fi.exists() && !fi.isSymLink()) {
        t.virhe = QStringLiteral("The file is no longer there.");
        return t;
    }
    if (!QFileInfo(kohdekansio).isDir()) {
        t.virhe = QStringLiteral("The folder %1 does not exist.").arg(QDir::toNativeSeparators(kohdekansio));
        return t;
    }
    if (QDir(kohdekansio).absolutePath() == fi.absolutePath()) {
        t.virhe = QStringLiteral("The file is already in that folder.");
        return t;
    }
    t.minne = QDir(kohdekansio).filePath(vapaaNimi(kohdekansio, fi.fileName()));
    if (fi.isDir()) {
        // Kansio siirtyy vain saman levyn sisällä (toiselle levylle kopio + poisto, ei vielä).
        t.ok = QDir().rename(polku, t.minne);
        if (!t.ok)
            t.virhe = QStringLiteral("Could not move the folder. Moving folders to another drive is not supported yet.");
    } else {
        // QFile::rename kopioi ja poistaa alkuperäisen vasta kopion onnistuttua, jos suora siirto ei käy (toinen levy).
        QFile f(polku);
        t.ok = f.rename(t.minne);
        if (!t.ok)
            t.virhe = QStringLiteral("Could not move: %1").arg(f.errorString());
    }
    if (!t.ok)
        t.minne.clear();
    return t;
}

Toimenpide roskakoriin(const QString &polku)
{
    Toimenpide t;
    t.roskakoriin = true;
    t.mista = polku;
    if (!QFileInfo::exists(polku)) {
        t.virhe = QStringLiteral("The file is no longer there.");
        return t;
    }
    // Vain roskakoriin, ei koskaan lopullista poistoa. Jos roskakoria ei ole (esim. verkkolevy),
    // moveToTrash epäonnistuu ja tiedosto jää paikalleen.
    QString roskakorissa;
    t.ok = QFile::moveToTrash(polku, &roskakorissa);
    t.minne = roskakorissa;
    if (!t.ok)
        t.virhe = QStringLiteral("Could not move to the Recycle Bin (network drives have none). The file was left where it is.");
    return t;
}

bool palauta(const Toimenpide &t, QString *virhe)
{
    auto epaonnistui = [virhe](const QString &v) {
        if (virhe)
            *virhe = v;
        return false;
    };
    if (!t.ok)
        return true;   // mitään ei tehty
    if (QFileInfo::exists(t.mista))
        return epaonnistui(QStringLiteral("%1 exists again, not overwritten.").arg(QDir::toNativeSeparators(t.mista)));
    if (t.minne.isEmpty() || !QFileInfo::exists(t.minne))
        return epaonnistui(t.roskakoriin ? QStringLiteral("Restore %1 from the Recycle Bin.").arg(QFileInfo(t.mista).fileName())
                                         : QStringLiteral("%1 is no longer where it was moved.").arg(QFileInfo(t.mista).fileName()));
    const bool ok = QFileInfo(t.minne).isDir() ? QDir().rename(t.minne, t.mista) : QFile::rename(t.minne, t.mista);
    if (!ok)
        return epaonnistui(t.roskakoriin ? QStringLiteral("Restore %1 from the Recycle Bin.").arg(QFileInfo(t.mista).fileName())
                                         : QStringLiteral("Could not move %1 back.").arg(QFileInfo(t.mista).fileName()));
    return true;
}

void kirjaa(const QString &loki, const Toimenpide &t, const QString &laji)
{
    QFile f(loki);
    if (!f.open(QIODevice::Append | QIODevice::Text))
        return;
    QJsonObject o{
        {QStringLiteral("time"), QDateTime::currentDateTime().toString(Qt::ISODate)},
        {QStringLiteral("action"), laji.isEmpty() ? (t.roskakoriin ? QStringLiteral("trash") : QStringLiteral("move")) : laji},
        {QStringLiteral("from"), t.mista},
        {QStringLiteral("to"), t.minne},
        {QStringLiteral("ok"), t.ok},
    };
    if (!t.virhe.isEmpty())
        o.insert(QStringLiteral("error"), t.virhe);
    f.write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
}

} // namespace merkit
