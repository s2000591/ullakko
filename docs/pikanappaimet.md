# Pikanäppäimet: varatut ja suunnitellut

**Sääntö (sama kuin Lipastossa):** pikanäppäimet tarkistetaan tästä tiedostosta **ennen kuin
uuden ominaisuuden tekeminen alkaa**. Jos näppäin on varattu, ristiriita ratkaistaan ja päätös
kirjataan tänne ennen toteutusta. Uusi näppäin lisätään tänne samalla kun se otetaan käyttöön.

**Pakollinen sääntö:** ydinkäyttö toimii pelkällä näppäimistöllä; poikkeukset kirjataan
([suunnitelma.md](suunnitelma.md)).

Näppäinten kirjaimet valitaan englanninkielisten toimintojen mukaan (Archive, Keep, Later…).
Samat näppäimet kuin Lipastossa, kun toiminto on sama (Del, F2, M, Ctrl+K, F1), jotta
ohjelmasta toiseen ei tarvitse opetella uutta.

## 1. Ensimmäinen versio (tunnistus) — käytössä v0.1.0

| Näppäin | Toiminto |
|---|---|
| ↑ ↓, PgUp PgDn, Home End | Liikkuminen listassa |
| Kirjoittaminen | Hyppää nimen alkuun (type-ahead) |
| Ctrl+F | Suodata (nimi, arvaus) |
| Tab / Shift+Tab | Kohdistus: kansiot ja ryhmät → tiedostolista → tiedot |
| Space | Tiedot ja esikatselu -paneeli näkyviin / piiloon |
| Ctrl+Enter | Avaa tiedosto oletusohjelmassa |
| Ctrl+Shift+Enter | Näytä tiedosto Resurssienhallinnassa |
| Enter | Right guess: arvaus oikein (listassa ja kortissa), valinta siirtyy seuraavaan (v0.2.0) |
| R | Review: käsittelytila, yksi tiedosto kerrallaan (v0.2.0); kortissa ← → / ↑ ↓ edellinen / seuraava, PgUp PgDn Home End vierittää, Esc tai R takaisin |
| Ctrl+I | Tilasto: osumatarkkuus arvauksittain (v0.2.0) |
| Ctrl+E | Omat sanat ja sivustot (rules.json) (v0.2.0) |
| W | Wrong guess: valitse oikea arvaus listasta (hiontavaihe). Huom. W ei toimi listan kirjoittamalla hyppäämisessä |
| 1–9 | Ryhmän valinta vasemmasta palkista (kun kohdistus siellä); Enter siirtyy listaan |
| Ctrl+O | Valitse läpikäytävä kansio |
| F5 | Käy kansio läpi uudelleen |
| Ctrl+K | Komentopaletti |
| F1 | Pikanäppäinlista (v0.6.0 alkaen vain F1: ? merkitsee) |
| Ctrl+Q | Lopeta |
| Ctrl+T | Teema: Light → Dark → System (v0.3.0) |
| G | Web search -moduuli (vain päällä ollessaan): hae valittu tiedosto verkosta (v0.4.0). Huom. kuten W, ei toimi listan kirjoittamalla hyppäämisessä |
| Ctrl+Shift+T | Teemavalitsin: nuolet esikatselevat, Enter pitää, Esc peruu (v0.3.0) |

## 2. Päätökset — käytössä v0.6.0 (17.12.2026)

Päätösnäppäin merkitsee valitut tiedostot (myös useampi Shift/Ctrl-valinnalla), ja valinta siirtyy
seuraavaan. Roskakoriin ja siirrot tehdään vasta X:llä.

| Näppäin | Toiminto |
|---|---|
| ? | Think about it: mietitään myöhemmin (oma ryhmä, ei piiloteta H:lla). Korvaa suunnitellun L (Later) (kehittäjä 17.12.2026) |
| A | To archive: odottaa arkistointia (pelkkä merkki, kehittäjä 17.12.2026) |
| M | Move to folder…: viimeksi käytetyt kohteet 1–9, 0 = toinen kansio |
| Del | To trash: roskakoriin (toteutus X) |
| K | Keep: säilytä paikallaan, käsitelty |
| U | Clear mark: merkki pois |
| X | Apply marks…: esikatselu, Enter/Esc peruu, Alt+A tekee |
| Ctrl+Z | Undo: viimeisin merkintä tai toteutus (tiedostot takaisin) |
| Ctrl+L | Log: tehdyt toiminnot |
| H | Hide handled: käsitellyt piiloon / näkyviin (muistetaan) |

Huom. kuten W ja G, kirjaimet A, M, K, U, X ja H eivät toimi listan kirjoittamalla hyppäämisessä
(suodatus Ctrl+F toimii).

## 3. Suunnitellut (myöhempi versio)

| Näppäin | Toiminto |
|---|---|
| A, sitten 1–9 | Varsinainen arkistointi: numero valitsee kohdekansion (kun arkistointi tehdään) |
| F2 | Nimeä uudelleen |
| Shift+Enter | Hyväksy koko ryhmän ehdotukset (esikatselu ensin, peruutus oletus) |
| Ctrl+Y | Tee uudelleen |
