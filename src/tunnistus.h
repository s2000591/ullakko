#pragma once
// Tunnistus (docs/tunnistus.md). Jokainen tunnistin lisää vihjeitä havaintoon; paataArvaus
// valitsee vahvimman. Apufunktiot ovat esillä testejä varten.

#include "havainto.h"

#include <QDate>
#include <QFileInfo>
#include <QHash>
#include <QSet>

// Sanalistat ja sivustoryhmät. Sisäänrakennetut + käyttäjän rules.json (docs/tunnistus.md).
struct Saannot {
    QList<std::pair<Arvaus, QStringList>> sanat;          // tekstistä etsittävät sanat arvauksittain
    QList<std::pair<QString, QStringList>> sivustot;      // ryhmä → palvelimen osat ("thomann.")
};
const Saannot &oletusSaannot();
// Lisää käyttäjän säännöt tiedostosta. false + virhe, jos tiedosto on rikki (säännöt ennallaan).
bool lataaSaannot(const QString &polku, Saannot &s, QString *virhe = nullptr);
QByteArray saantopohja();   // uuden rules.json-tiedoston sisältö
QString saantotunnus(Arvaus a);   // "Receipt", "Invoice", "Manual", "Article", "Official"

struct AsennettuOhjelma {
    QString nimi;
    QString versio;
    QDate asennettu;
};

// Kansion yhteiset tiedot läpikäyntiä varten (rakennetaan kerran).
struct Konteksti {
    QList<AsennettuOhjelma> asennetut;
    QHash<QString, qint64> koot;      // nimi pienillä → koko (kopioiden alkuperäiset)
    QSet<QString> kansiot;            // alikansioiden nimet pienillä (puretut paketit)
    QSet<QString> tiedostot;          // tiedostojen nimet pienillä
    // Testejä varten (ja muilla kuin Windowsilla): polku → Zone.Identifier-tietovirran sisältö.
    QHash<QString, QString> latausosoitteet;
    bool lueSisalto = true;           // false = vain nimi ja metatiedot (testit)
    Saannot saannot = oletusSaannot();
};

Konteksti rakennaKonteksti(const QFileInfoList &sisalto);
QList<AsennettuOhjelma> asennetutOhjelmat();   // Windowsin rekisteristä (muualla tyhjä)

// Tunnistaa yhden tiedoston tai kansion. Turvallinen kutsua taustasäikeestä.
Havainto tunnista(const QFileInfo &tiedosto, const Konteksti &k);

// --- Apufunktiot (testattavat) ---
struct Latausosoite {
    QString palvelin, osoite, sivu;
};
Latausosoite puraZoneIdentifier(const QString &sisalto);
QList<Vihje> nimenVihjeet(const QString &nimi);
QList<Vihje> tekstinVihjeet(const QString &teksti, const Saannot &s = oletusSaannot());   // PDF:n / Wordin teksti
QList<Vihje> lahteenVihjeet(const QString &palvelin, const QString &paate, const Saannot &s = oletusSaannot());
QString lahteenRyhma(const QString &palvelin, const Saannot &s = oletusSaannot());   // "shop", ...
QString toimistotiedostonTeksti(const QString &polku);         // .docx / .odt teksti (tyhjä, jos ei saatu)
QStringList zipinSisalto(const QString &polku, int enintaan = 2000);
QString sisallonKuvaus(const QStringList &nimet);               // "Contains 12 audio files, 1 PDF"
QString normalisoi(const QString &s);                           // vertailuun: pienet, vain kirjaimet ja numerot
const AsennettuOhjelma *loydaAsennettu(const QString &tuote, const QString &tiedostonimi,
                                       const QList<AsennettuOhjelma> &asennetut);
