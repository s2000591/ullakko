#pragma once
// Kaksirivinen listarivi: nimi, koko ja ikä; alla himmeämpänä arvaus ja perustelu.

#include "havainto.h"

#include <QColor>
#include <QStyledItemDelegate>

// Värit roolien kautta, jotta teemat on helppo lisätä myöhemmin (docs/suunnitelma.md).
struct Varit {
    QColor teksti{0x1f, 0x23, 0x28};
    QColor himmea{0x6a, 0x73, 0x7d};
    QColor valinta{0xdc, 0xe9, 0xfb};
    QColor kohdistus{0x2b, 0x6c, 0xb0};
    QColor varma{0x2f, 0x85, 0x5a};
    QColor todennakoinen{0x2b, 0x6c, 0xb0};
    QColor arvaus{0xc0, 0x7a, 0x21};
    QColor tuntematon{0x9a, 0xa0, 0xa6};
    QColor korjattu{0x8b, 0x3f, 0xc0};
};
const Varit &varit();                     // nykyisen teeman värit
namespace teemat { struct Teema; }
Varit varitTeemasta(const teemat::Teema &t);
QColor varmuudenVari(Varmuus v);

QString kuvaaIka(const QDateTime &aika);          // "3 days", "2 years"
QString kuvaaArvaus(const Havainto &h);           // "Invoice · likely" / "Receipt · corrected by you"
QString kuvaaMerkki(const Havainto &h);           // "To move → D:\Music", tyhjä jos ei merkkiä (v0.6.0)

class Rividelegaatti : public QStyledItemDelegate {
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override;
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &i) const override;
};
