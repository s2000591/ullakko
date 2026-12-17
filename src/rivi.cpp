#include "rivi.h"
#include "malli.h"
#include "teemat.h"

#include <QApplication>
#include <QDir>
#include <QLocale>
#include <QPainter>

// Roolit teemamoottorista (teemat.h, yhteinen Kotiruudun kanssa). Ullakon omat roolit:
// varma = Onnistui, todennäköinen = Linkki, arvaus = Käynnissä, korjattu = Virheen ja Linkin
// välinen violetti (yksiväriteemoissa kirkas). Testi: teematLuettaviaUllakossa.
Varit varitTeemasta(const teemat::Teema &t)
{
    using teemat::sekoita;
    using teemat::Rooli;
    Varit v;
    v.teksti = t.teksti;
    // Toissijainen teksti ja valinnan tausta mukautuvat: himmennetään vain niin paljon kuin
    // kontrasti sallii (esim. Solarizedissa teksti on jo valmiiksi pehmeä).
    double h = 0.3;
    while (h > 0.0 && teemat::kontrasti(sekoita(t.teksti, t.pohja, h), t.pohja) < 4.5)
        h -= 0.02;
    v.himmea = sekoita(t.teksti, t.pohja, qMax(0.0, h));
    double s = t.tumma ? 0.35 : 0.2;
    while (s > 0.06 && (teemat::kontrasti(t.teksti, sekoita(t.pohja, t.korostus, s)) < 4.5
                        || teemat::kontrasti(v.himmea, sekoita(t.pohja, t.korostus, s)) < 3.0))
        s -= 0.02;
    v.valinta = sekoita(t.pohja, t.korostus, s);
    v.kohdistus = teemat::kontrasti(t.korostus, t.pohja) >= 3.0 ? t.korostus : t.kirkas;
    v.varma = teemat::rooliVari(t, Rooli::Onnistui);
    v.todennakoinen = teemat::rooliVari(t, Rooli::Linkki);
    v.arvaus = teemat::rooliVari(t, Rooli::Kaynnissa);
    v.tuntematon = t.himmea;
    v.korjattu = t.roolit.isEmpty() ? t.kirkas : sekoita(teemat::rooliVari(t, Rooli::Virhe), teemat::rooliVari(t, Rooli::Linkki), 0.5);
    return v;
}

const Varit &varit()
{
    static Varit v;
    static QString id;
    const teemat::Teema &t = teemat::nykyinen();
    if (t.id != id) {
        v = varitTeemasta(t);
        id = t.id;
    }
    return v;
}

QColor varmuudenVari(Varmuus v)
{
    switch (v) {
    case Varmuus::Sure: return varit().varma;
    case Varmuus::Likely: return varit().todennakoinen;
    case Varmuus::Guess: return varit().arvaus;
    case Varmuus::Unknown: break;
    }
    return varit().tuntematon;
}

QString kuvaaIka(const QDateTime &aika)
{
    if (!aika.isValid())
        return {};
    const qint64 paivia = aika.daysTo(QDateTime::currentDateTime());
    if (paivia < 1)
        return QStringLiteral("today");
    if (paivia < 2)
        return QStringLiteral("yesterday");
    if (paivia < 31)
        return QStringLiteral("%1 days").arg(paivia);
    if (paivia < 365)
        return QStringLiteral("%1 month%2").arg(paivia / 30).arg(paivia / 30 == 1 ? "" : "s");
    return QStringLiteral("%1 year%2").arg(paivia / 365).arg(paivia / 365 == 1 ? "" : "s");
}

QString kuvaaArvaus(const Havainto &h)
{
    if (h.korjattu)
        return QStringLiteral("%1 · corrected by you").arg(arvauksenNimi(h.korjaus));
    if (h.vahvistettu)
        return QStringLiteral("%1 · checked ✓").arg(arvauksenNimi(h.arvaus));
    return QStringLiteral("%1 · %2").arg(arvauksenNimi(h.arvaus), varmuudenNimi(h.varmuus));
}

QString kuvaaMerkki(const Havainto &h)
{
    const Merkinta &m = h.merkinta;
    switch (m.merkki) {
    case Merkki::Ei: return {};
    case Merkki::Mieti: return QStringLiteral("? Think about it");
    case Merkki::Siirra:
        return QStringLiteral("To move → %1").arg(QDir::toNativeSeparators(m.kohde));
    default: return merkinNimi(m.merkki);
    }
}

namespace {
constexpr int Reuna = 8;

const Havainto &havaintoIndeksista(const QModelIndex &i)
{
    const auto *proxy = qobject_cast<const QSortFilterProxyModel *>(i.model());
    const QModelIndex lahde = proxy ? proxy->mapToSource(i) : i;
    return static_cast<const Havaintomalli *>(lahde.model())->havainto(lahde.row());
}
} // namespace

QSize Rividelegaatti::sizeHint(const QStyleOptionViewItem &o, const QModelIndex &) const
{
    const QFontMetrics fm(o.font);
    return {200, fm.height() * 2 + Reuna + 6};
}

void Rividelegaatti::paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const
{
    const Havainto &h = havaintoIndeksista(i);
    const Varit &v = varit();
    p->save();
    const QRect r = o.rect;
    const bool valittu = o.state & QStyle::State_Selected;
    if (valittu)
        p->fillRect(r, v.valinta);
    // Kohdistus näkyy aina selvästi (näppäimistösääntö): paksu palkki vasemmassa reunassa.
    if (o.state & QStyle::State_HasFocus)
        p->fillRect(QRect(r.left(), r.top(), 3, r.height()), v.kohdistus);

    const QFontMetrics fm(o.font);
    const int x = r.left() + Reuna + 14;
    const int y1 = r.top() + Reuna / 2 + 2;
    const int y2 = y1 + fm.height() + 2;

    // Varmuuden väripiste.
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(Qt::NoPen);
    p->setBrush(h.korjattu ? v.korjattu : varmuudenVari(h.varmuus));
    p->drawEllipse(QPointF(r.left() + Reuna + 3, y1 + fm.height() / 2.0), 4, 4);

    // Rivi 1: nimi vasemmalla, koko ja ikä oikealla.
    QString oikea = kuvaaIka(h.luotu);
    if (!h.kansio)
        oikea = QLocale(QLocale::English).formattedDataSize(h.koko, 1, QLocale::DataSizeTraditionalFormat) + QStringLiteral("   ") + oikea;
    const int oikeaLeveys = fm.horizontalAdvance(oikea);
    QFont lihava = o.font;
    lihava.setWeight(QFont::DemiBold);
    p->setFont(lihava);
    p->setPen(v.teksti);
    const QRect nimiAlue(x, y1, r.width() - (x - r.left()) - oikeaLeveys - 2 * Reuna, fm.height());
    p->drawText(nimiAlue, Qt::AlignLeft | Qt::AlignVCenter,
                QFontMetrics(lihava).elidedText(h.nimi, Qt::ElideMiddle, nimiAlue.width()));
    p->setFont(o.font);
    p->setPen(v.himmea);
    p->drawText(QRect(r.right() - Reuna - oikeaLeveys, y1, oikeaLeveys, fm.height()), Qt::AlignRight | Qt::AlignVCenter, oikea);

    // Rivi 2: arvaus · perustelu · tärkein lisätieto.
    QStringList osat{kuvaaArvaus(h)};
    if (!h.perustelut.isEmpty())
        osat.append(h.perustelut.first());
    for (const QString &t : h.tiedot)
        if (t.startsWith(QLatin1String("Already")) || t.startsWith(QLatin1String("Contains"))
            || t.startsWith(QLatin1String("Downloaded from"))) {
            osat.append(t);
            break;
        }
    QRect toinen(x, y2, r.width() - (x - r.left()) - Reuna, fm.height());
    // Päätösmerkki ensin, korostusvärillä ja lihavana, jotta merkityt erottuvat listasta (v0.6.0).
    const QString merkki = kuvaaMerkki(h);
    if (!merkki.isEmpty()) {
        p->setFont(lihava);
        p->setPen(v.kohdistus);
        const QString t = QFontMetrics(lihava).elidedText(merkki, Qt::ElideMiddle, toinen.width() / 2) + QStringLiteral("   ");
        p->drawText(toinen, Qt::AlignLeft | Qt::AlignVCenter, t);
        toinen.setLeft(toinen.left() + QFontMetrics(lihava).horizontalAdvance(t));
        p->setFont(o.font);
        p->setPen(v.himmea);
    }
    p->drawText(toinen, Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(osat.join(QStringLiteral("  ·  ")), Qt::ElideRight, toinen.width()));
    p->restore();
}
