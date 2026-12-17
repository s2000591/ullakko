#include "malli.h"

int Havaintomalli::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(havainnot_.size());
}

QVariant Havaintomalli::data(const QModelIndex &i, int rooli) const
{
    if (!i.isValid() || i.row() >= havainnot_.size())
        return {};
    const Havainto &h = havainnot_.at(i.row());
    switch (rooli) {
    case Qt::DisplayRole:   // myös kirjoittamalla hyppääminen (type-ahead)
        return h.nimi;
    case Qt::ToolTipRole:
        return h.polku;
    case HavaintoRooli:
        return i.row();
    case ArvausRooli:
        return int(h.nakyva());
    default:
        return {};
    }
}

void Havaintomalli::tyhjenna()
{
    beginResetModel();
    havainnot_.clear();
    endResetModel();
}

void Havaintomalli::lisaa(const Havainto &h)
{
    const int n = int(havainnot_.size());
    beginInsertRows({}, n, n);
    havainnot_.append(h);
    endInsertRows();
}

void Havaintomalli::korjaa(int rivi, Arvaus oikea)
{
    Havainto &h = havainnot_[rivi];
    h.korjattu = oikea != h.arvaus;
    h.korjaus = oikea;
    h.vahvistettu = !h.korjattu;
    emit dataChanged(index(rivi), index(rivi));
}

void Havaintomalli::vahvista(int rivi)
{
    Havainto &h = havainnot_[rivi];
    h.korjattu = false;
    h.vahvistettu = true;
    emit dataChanged(index(rivi), index(rivi));
}

void Havaintomalli::merkitse(int rivi, const Merkinta &m)
{
    havainnot_[rivi].merkinta = m;
    emit dataChanged(index(rivi), index(rivi));
}

int Havaintomalli::rivi(const QString &polku) const
{
    for (int i = 0; i < havainnot_.size(); ++i)
        if (havainnot_.at(i).polku == polku)
            return i;
    return -1;
}

void Havaintomalli::poista(const QString &polku)
{
    const int r = rivi(polku);
    if (r < 0)
        return;
    beginRemoveRows({}, r, r);
    havainnot_.removeAt(r);
    endRemoveRows();
}

void Suodatin::asetaPiilotaKasitellyt(bool p)
{
    piilota_ = p;
    invalidateFilter();
}

void Suodatin::asetaRyhma(int ryhma)
{
    ryhma_ = ryhma;
    invalidateFilter();
}

void Suodatin::asetaTeksti(const QString &t)
{
    teksti_ = t;
    invalidateFilter();
}

bool Suodatin::filterAcceptsRow(int rivi, const QModelIndex &vanhempi) const
{
    const auto *m = static_cast<const Havaintomalli *>(sourceModel());
    const Havainto &h = m->havainto(rivi);
    Q_UNUSED(vanhempi)
    if (ryhma_ >= 0 && int(h.nakyva()) != ryhma_)
        return false;
    if (ryhma_ <= MerkkiRyhma) {
        if (merkinRyhma(h.merkinta.merkki) != ryhma_)
            return false;   // merkkiryhmä näyttää merkityt myös, kun käsitellyt on piilotettu
    } else if (piilota_ && h.kasitelty()) {
        return false;
    }
    if (teksti_.isEmpty())
        return true;
    return h.nimi.contains(teksti_, Qt::CaseInsensitive) || arvauksenNimi(h.nakyva()).contains(teksti_, Qt::CaseInsensitive)
           || h.lahde.contains(teksti_, Qt::CaseInsensitive);
}

bool Suodatin::lessThan(const QModelIndex &a, const QModelIndex &b) const
{
    // Ryhmät näkymän järjestyksessä, ryhmän sisällä uusimmat ensin.
    const auto *m = static_cast<const Havaintomalli *>(sourceModel());
    const Havainto &x = m->havainto(a.row());
    const Havainto &y = m->havainto(b.row());
    const int ix = int(kaikkiArvaukset().indexOf(x.nakyva()));
    const int iy = int(kaikkiArvaukset().indexOf(y.nakyva()));
    if (ix != iy)
        return ix < iy;
    if (x.luotu != y.luotu)
        return x.luotu > y.luotu;
    return x.nimi.compare(y.nimi, Qt::CaseInsensitive) < 0;
}
