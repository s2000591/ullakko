#pragma once
// Yhden tiedoston tunnistuksen tulos: arvaus, varmuus ja perustelut.

#include "arvaus.h"
#include "merkit.h"

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// Tunnistimen antama vihje: "tämä on X, pisteitä N, koska ...".
struct Vihje {
    Arvaus arvaus;
    int pisteet;          // 10 = heikko vihje, 30 = vahva, 60 = varma yksinään
    QString perustelu;    // selkokielinen, englanniksi
};

struct Havainto {
    QString polku;
    QString nimi;
    bool kansio = false;
    qint64 koko = 0;
    QDateTime luotu, muokattu, avattu;
    bool pilvessa = false;     // OneDriven "vain pilvessä": sisältöä ei luettu

    QString lahde;             // latausosoitteen palvelin, esim. "www.thomann.de"
    QString lahdeOsoite;       // koko HostUrl
    QString lahdeSivu;         // ReferrerUrl
    QString tuote, valmistaja; // exen / MSI:n versiotiedoista (Windows), esim. haku verkosta
    QStringList tiedot;        // muut näytettävät tiedot ("Already installed: ...", "Contains 12 VST plugins")
    QString sisaltoKatkelma;   // PDF:n tai tekstin alku esikatselua varten

    QList<Vihje> vihjeet;

    // Päätelty (paataArvaus)
    Arvaus arvaus = Arvaus::Unknown;
    Varmuus varmuus = Varmuus::Unknown;
    QStringList perustelut;    // arvausta tukevat perustelut vahvimmasta alkaen

    // Käyttäjän arvio hiontaa varten: Enter = arvaus oikein, W = väärin (korjaus).
    bool vahvistettu = false;
    // Käyttäjän korjaus (W): ohittaa arvauksen näkymässä.
    bool korjattu = false;
    Arvaus korjaus = Arvaus::Unknown;
    Arvaus nakyva() const { return korjattu ? korjaus : arvaus; }
    bool tarkistettu() const { return vahvistettu || korjattu; }

    // Päätösmerkki (v0.6.0): ?, A, M, Del, K. Säilyy marks.json-tiedostossa.
    Merkinta merkinta;
    // Käsitelty = päätös tehty (? ei ole päätös: se jää näkyviin, vaikka käsitellyt piilotetaan).
    bool kasitelty() const { return merkinta.merkki != Merkki::Ei && merkinta.merkki != Merkki::Mieti; }
};

// Valitsee vihjeistä arvauksen (eniten pisteitä) ja varmuuden.
void paataArvaus(Havainto &h);
