#pragma once
// Havaintojen lista ja suodatus (ryhmä + teksti).

#include "havainto.h"

#include <QAbstractListModel>
#include <QSortFilterProxyModel>

class Havaintomalli : public QAbstractListModel {
    Q_OBJECT
public:
    enum Rooli { HavaintoRooli = Qt::UserRole + 1, ArvausRooli };
    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &i, int rooli) const override;

    void tyhjenna();
    void lisaa(const Havainto &h);
    const Havainto &havainto(int rivi) const { return havainnot_.at(rivi); }
    const QList<Havainto> &kaikki() const { return havainnot_; }
    void korjaa(int rivi, Arvaus oikea);   // W: käyttäjän korjaus (sama kuin arvaus = oikein)
    void vahvista(int rivi);               // Enter: arvaus oikein
    void merkitse(int rivi, const Merkinta &m);   // päätösmerkki (v0.6.0)
    int rivi(const QString &polku) const;         // -1 = ei listassa
    void poista(const QString &polku);            // tiedosto siirretty tai roskakorissa

private:
    QList<Havainto> havainnot_;
};

class Suodatin : public QSortFilterProxyModel {
    Q_OBJECT
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void asetaRyhma(int ryhma);              // -1 = kaikki, muuten int(Arvaus)
    void asetaTeksti(const QString &t);
    void asetaPiilotaKasitellyt(bool p);     // H (v0.6.0)
    bool piilotaKasitellyt() const { return piilota_; }
    // Ryhmä päätösmerkin mukaan: MerkkiRyhma - int(Merkki), esim. "To trash".
    static constexpr int MerkkiRyhma = -10;
    static int merkinRyhma(Merkki m) { return MerkkiRyhma - int(m); }

protected:
    bool filterAcceptsRow(int rivi, const QModelIndex &vanhempi) const override;
    bool lessThan(const QModelIndex &a, const QModelIndex &b) const override;

private:
    int ryhma_ = -1;
    QString teksti_;
    bool piilota_ = false;
};
