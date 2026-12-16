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
| F1, ? | Pikanäppäinlista |
| Ctrl+Q | Lopeta |
| Ctrl+T | Teema: Light → Dark → System (v0.3.0) |
| G | Web search -moduuli (vain päällä ollessaan): hae valittu tiedosto verkosta (v0.4.0). Huom. kuten W, ei toimi listan kirjoittamalla hyppäämisessä |
| Ctrl+Shift+T | Teemavalitsin: nuolet esikatselevat, Enter pitää, Esc peruu (v0.3.0) |

## 2. Suunnitellut (päätökset, myöhempi versio)

| Näppäin | Toiminto |
|---|---|
| Enter | Hyväksy ehdotus; valinta siirtyy seuraavaan käsittelemättömään (sama merkitys kuin hionnan "oikein") |
| Del | Poista (roskakoriin) |
| A, sitten 1–9 | Archive: numero valitsee kohdekansion (ehdotetut ja viimeksi käytetyt) |
| M | Siirrä… (kansion valinta, kuten Lipastossa) |
| K | Keep: säilytä (jätä paikalleen, merkitään käsitellyksi) |
| L | Later: myöhemmin (piiloon, kunnes palautetaan) |
| F2 | Nimeä uudelleen |
| Shift+Enter | Hyväksy koko ryhmän ehdotukset (esikatselu ensin, peruutus oletus) |
| Ctrl+Z / Ctrl+Y | Kumoa / tee uudelleen |
| Ctrl+L | Loki (tehdyt toiminnot, peruminen) |
| H | Hide handled: käsitellyt piiloon / näkyviin (myös asetus) |

Huom. W varataan jo ensimmäisessä versiossa arvauksen korjaamiseen; päätösnäppäimet on valittu
niin, ettei niissä ole ristiriitaa (K, L, A, M eivät ole käytössä versiossa 1).
