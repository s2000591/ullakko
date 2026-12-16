#include "rivi.h"
#include "malli.h"

#include <QApplication>
#include <QLocale>
#include <QPainter>

const Varit &varit()
{
    // Vaalea sarja oletuksena; tumma, kun Windowsin tumma tila antaa tumman paletin
    // (Qt 6.5+: Fusionin standardPalette seuraa järjestelmän väriteemaa). Ilman tätä
    // tummat tekstivärit katosivat tummaa taustaa vasten (bugi 16.12.2026).
    static const Varit vaalea;
    static const Varit tumma = [] {
        Varit v;
        v.teksti = QColor(0xe6, 0xed, 0xf3);
        v.himmea = QColor(0x9d, 0xa7, 0xb3);
        v.valinta = QColor(0x1f, 0x3a, 0x5f);
        v.kohdistus = QColor(0x58, 0xa6, 0xff);
        v.varma = QColor(0x3f, 0xb9, 0x50);
        v.todennakoinen = QColor(0x58, 0xa6, 0xff);
        v.arvaus = QColor(0xd2, 0x99, 0x22);
        v.tuntematon = QColor(0x8b, 0x94, 0x9e);
        v.korjattu = QColor(0xbc, 0x8c, 0xff);
        return v;
    }();
    return QApplication::palette().color(QPalette::Base).lightness() < 128 ? tumma : vaalea;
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
    const QRect toinen(x, y2, r.width() - (x - r.left()) - Reuna, fm.height());
    p->drawText(toinen, Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(osat.join(QStringLiteral("  ·  ")), Qt::ElideRight, toinen.width()));
    p->restore();
}
