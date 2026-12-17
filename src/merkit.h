#pragma once
// Päätösmerkit (v0.6.0): käyttäjä merkitsee tiedostot ensin, ja roskakoriin ja siirrot tehdään
// kerralla esikatselun kautta (kehittäjä 17.12.2026: "ensin merkit, sitten kerralla").
// Merkit säilyvät datakansiossa (marks.json), tehdyt toiminnot lokissa (actions.jsonl).
// Ei käyttöliittymää: testattava erikseen (tests/testit.cpp).

#include <QHash>
#include <QList>
#include <QString>

enum class Merkki {
    Ei,           // ei merkkiä
    Mieti,        // ?: mietitään myöhemmin (oma ryhmä, ei piiloteta)
    Arkistoon,    // A: odottaa arkistointia (pelkkä merkki, kehittäjä 17.12.2026)
    Siirra,       // M: siirretään valittuun kansioon (toteutus X)
    Roskakoriin,  // Del: roskakoriin (toteutus X)
    Pida,         // K: säilytetään paikallaan, käsitelty
};

QString merkinNimi(Merkki m);            // "Think about it", "To archive" …
const QList<Merkki> &kaikkiMerkit();     // ryhmien järjestys (ilman Ei)

struct Merkinta {
    Merkki merkki = Merkki::Ei;
    QString kohde;   // Siirra: kohdekansio
};

namespace merkit {

QHash<QString, Merkinta> lataa(const QString &tiedosto);
bool tallenna(const QString &tiedosto, const QHash<QString, Merkinta> &merkinnat);

// Vapaa nimi kohdekansiossa: "lasku.pdf" → "lasku (2).pdf", jos lasku.pdf on jo olemassa.
// Ei koskaan ylikirjoiteta (docs/rajatapaukset.md, Nimiristiriita).
QString vapaaNimi(const QString &kansio, const QString &nimi);

// Yksi tehty tiedostotoiminto. Palautus (Ctrl+Z) käyttää samoja tietoja.
struct Toimenpide {
    bool roskakoriin = false;
    QString mista;      // alkuperäinen polku
    QString minne;      // uusi polku (siirto) tai polku roskakorissa (jos järjestelmä kertoo)
    bool ok = false;
    QString virhe;      // englanniksi, näytetään käyttäjälle
};

Toimenpide siirra(const QString &polku, const QString &kohdekansio);
Toimenpide roskakoriin(const QString &polku);
bool palauta(const Toimenpide &t, QString *virhe);   // siirto takaisin / roskakorista takaisin

void kirjaa(const QString &loki, const Toimenpide &t, const QString &laji = {});

} // namespace merkit
