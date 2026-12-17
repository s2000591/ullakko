#include "esikatselu.h"
#include "rivi.h"
#include "tunnistus.h"

#include <QFileInfo>
#include <QFontDatabase>
#include <QImageReader>
#include <QLabel>
#include <QPainter>
#include <QPdfDocument>
#include <QVBoxLayout>

namespace {
QLabel *teeLabel(QWidget *p, bool valittava = true)
{
    auto *l = new QLabel(p);
    l->setWordWrap(true);
    l->setTextFormat(Qt::PlainText);
    if (valittava)
        l->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    return l;
}

QLabel *otsikko(QWidget *p, const QString &t)
{
    auto *l = new QLabel(t, p);
    QFont f = l->font();
    f.setWeight(QFont::DemiBold);
    f.setPointSizeF(f.pointSizeF() * 0.9);
    l->setFont(f);
    l->setProperty("himmeaOtsikko", true);  // väri: Esikatselu::paivitaVarit (teeman mukaan)
    QPalette pa = l->palette();
    pa.setColor(QPalette::WindowText, varit().himmea);
    l->setPalette(pa);
    return l;
}

QString luettelo(const QStringList &l)
{
    QStringList r;
    for (const QString &s : l)
        r.append(QStringLiteral("• ") + s);
    return r.join(u'\n');
}
} // namespace

Esikatselu::Esikatselu(QWidget *parent) : QScrollArea(parent)
{
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    auto *sisus = new QWidget;
    auto *l = new QVBoxLayout(sisus);
    l->setContentsMargins(14, 12, 14, 12);
    l->setSpacing(6);

    nimi_ = teeLabel(sisus);
    QFont f = nimi_->font();
    f.setWeight(QFont::DemiBold);
    f.setPointSizeF(f.pointSizeF() * 1.15);
    nimi_->setFont(f);
    arvaus_ = teeLabel(sisus, false);
    merkki_ = teeLabel(sisus, false);
    merkki_->hide();
    perustelut_ = teeLabel(sisus);
    tiedot_ = teeLabel(sisus);
    kuva_ = new QLabel(sisus);
    kuva_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    teksti_ = teeLabel(sisus);
    teksti_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    l->addWidget(nimi_);
    l->addWidget(arvaus_);
    l->addWidget(merkki_);
    l->addSpacing(6);
    l->addWidget(otsikko(sisus, QStringLiteral("WHY")));
    l->addWidget(perustelut_);
    l->addSpacing(6);
    l->addWidget(otsikko(sisus, QStringLiteral("DETAILS")));
    l->addWidget(tiedot_);
    l->addSpacing(6);
    l->addWidget(kuva_);
    l->addWidget(teksti_);
    l->addStretch();
    setWidget(sisus);
    nayta(nullptr);
}

void Esikatselu::nayta(const Havainto *h)
{
    kuva_->clear();
    kuva_->hide();
    teksti_->hide();
    if (!h) {
        nimi_->setText(QStringLiteral("Nothing selected"));
        arvaus_->clear();
        perustelut_->clear();
        tiedot_->clear();
        merkki_->hide();
        return;
    }
    // Päätösmerkki (v0.6.0).
    const QString merkki = kuvaaMerkki(*h);
    merkki_->setVisible(!merkki.isEmpty());
    if (!merkki.isEmpty()) {
        QFont mf = merkki_->font();
        mf.setWeight(QFont::DemiBold);
        merkki_->setFont(mf);
        merkki_->setText(QStringLiteral("Marked: ") + merkki);
        QPalette mp = merkki_->palette();
        mp.setColor(QPalette::WindowText, varit().kohdistus);
        merkki_->setPalette(mp);
    }
    nimi_->setText(h->nimi);
    QFont f = arvaus_->font();
    f.setPointSizeF(QFont().pointSizeF() * 1.3);
    f.setWeight(QFont::DemiBold);
    arvaus_->setFont(f);
    arvaus_->setText(kuvaaArvaus(*h));
    QPalette pa = arvaus_->palette();
    pa.setColor(QPalette::WindowText, h->korjattu ? varit().korjattu : varmuudenVari(h->varmuus));
    arvaus_->setPalette(pa);

    QStringList perustelut = h->perustelut;
    if (h->korjattu)
        perustelut.prepend(QStringLiteral("Ullakko guessed: %1 (%2)").arg(arvauksenNimi(h->arvaus), varmuudenNimi(h->varmuus)));
    perustelut_->setText(luettelo(perustelut));

    QStringList tiedot = h->tiedot;
    if (!h->lahdeOsoite.isEmpty())
        tiedot.append(QStringLiteral("Address: ") + h->lahdeOsoite);
    if (!h->lahdeSivu.isEmpty() && h->lahdeSivu != h->lahdeOsoite)
        tiedot.append(QStringLiteral("From page: ") + h->lahdeSivu);
    tiedot.append(QStringLiteral("Added: ") + h->luotu.toString(QStringLiteral("d.M.yyyy HH:mm")));
    tiedot.append(QStringLiteral("Folder: ") + QFileInfo(h->polku).absolutePath());
    tiedot_->setText(luettelo(tiedot));

    if (h->pilvessa || h->kansio)
        return;
    const QString paate = QFileInfo(h->nimi).suffix().toLower();
    const int leveys = qMax(160, viewport()->width() - 40);
    if (paate == u"pdf") {
        QPdfDocument pdf;
        if (pdf.load(h->polku) == QPdfDocument::Error::None && pdf.pageCount() > 0) {
            const QSizeF s = pdf.pagePointSize(0);
            const QSize koko(leveys, qRound(leveys * s.height() / qMax(1.0, s.width())));
            const QImage kuva = pdf.render(0, koko);
            QImage taustalla(kuva.size(), QImage::Format_RGB32);
            taustalla.fill(Qt::white);
            QPainter(&taustalla).drawImage(0, 0, kuva);
            kuva_->setPixmap(QPixmap::fromImage(taustalla));
            kuva_->show();
        }
    } else if (QImageReader(h->polku).canRead()) {
        QImageReader r(h->polku);
        r.setAutoTransform(true);
        const QSize s = r.size();
        if (s.isValid() && s.width() > leveys)
            r.setScaledSize(QSize(leveys, qRound(leveys * double(s.height()) / s.width())));
        const QImage kuva = r.read();
        if (!kuva.isNull()) {
            kuva_->setPixmap(QPixmap::fromImage(kuva));
            kuva_->show();
        }
    } else if (paate == u"zip") {
        const QStringList nimet = zipinSisalto(h->polku, 40);
        if (!nimet.isEmpty()) {
            teksti_->setText(nimet.join(u'\n') + (nimet.size() >= 40 ? QStringLiteral("\n…") : QString()));
            teksti_->show();
        }
    } else if (!h->sisaltoKatkelma.isEmpty()) {
        teksti_->setText(h->sisaltoKatkelma);
        teksti_->show();
    }
}

void Esikatselu::paivitaVarit()
{
    for (QLabel *l : findChildren<QLabel *>())
        if (l->property("himmeaOtsikko").toBool()) {
            QPalette pa = l->palette();
            pa.setColor(QPalette::WindowText, varit().himmea);
            l->setPalette(pa);
        }
}
