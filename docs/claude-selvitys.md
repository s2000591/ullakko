# Claude-selvitys: epäselvät tiedostot Claude Coden selvitettäviksi

**Tila:** idea, kirjattu 17.12.2026. Ei toteutuslupaa.
**Moduuli:** Claude-selvitys (oletuksena pois, ei näy mitenkään, kun se on pois).

## Idea (kehittäjä 17.12.2026)

Ullakko tekee listan tiedostoista, jotka eivät selviä heti, esim. sekavat exet. Kehittäjä
käskee Claude Codea selvittämään, mitä ne ovat. Tulokset tuodaan takaisin Ullakkoon.

## Periaate: tekoäly ei ole Ullakon sisällä

- Ullakko vain **kirjoittaa tiedoston** ja **lukee tiedoston**. Se ei itse ota yhteyttä
  mihinkään, joten "Paikallinen"-periaate ([suunnitelma.md](suunnitelma.md)) pysyy voimassa.
- Selvitys (verkkohaut ym.) tehdään Ullakon ulkopuolella Claude Codessa.
- Ohjelma toimii täysin ilman tätä moduulia, eikä Store-versioon tarvita API-avaimia.
- Eroaa muutosjonon "Tekoälytunnistus"-ideasta, jossa tekoäly olisi ohjelman sisällä.

## Kulku

1. Ullakko vie selvitettävät tiedostot, esim. `selvitettavat.json` (oletuksena ne, joiden arvaus
   on "tuntematon" tai "arvaus"; käyttäjä voi lisätä tiedostoja itse).
2. Kehittäjä ajaa Claude Coden, joka lukee listan ja kirjoittaa vastaukset, esim.
   `selvitetyt.json`.
3. Ullakko tuo vastaukset. **Claude Code saa merkitä tiedostot suoraan tunnistetuiksi**
   (kehittäjä 17.12.2026), eli erillistä hyväksyntää ei tarvita.
4. **Jokaisesta kirjataan, mitä tiedosto oikeastaan oli** (kehittäjä 17.12.2026): selitys
   näytetään perusteluna (esim. "Identified by Claude Code: installer for Focusrite Control 3.4"),
   ja se säilyy lokissa kuten käyttäjän korjaukset (`corrections.jsonl`).

## Mitä Ullakko liittää listaan

Kaikki, minkä Ullakko saa selville itse, jotta selvitys on helpompi ja lista lyhyempi. Suurin osa
on jo tunnistimissa ([tunnistus.md](tunnistus.md)):

- polku, nimi, koko, päivämäärät, tyyppi (MIME)
- **Zone.Identifier**: `HostUrl` ja `ReferrerUrl` (latausosoite)
- **exen versiotiedot**: ProductName, CompanyName, FileDescription, versio
- **digitaalinen allekirjoitus**: allekirjoittajan nimi
- MSI:n yhteenvetotiedot
- Ullakon oma arvaus, varmuus ja perustelu
- **uusi: SHA-256-tiiviste**, jolla tiedoston voi tunnistaa nimestä riippumatta (esim.
  VirusTotal-haku tiivisteellä tai sama tiedosto myöhemmin eri nimellä)

## Sääntö Claude Codelle

**Tuntemattomia exejä ei koskaan ajeta.** Selvitys tehdään vain metatiedoista ja verkkohauista.
Sääntö kirjataan Claude Coden ohjeisiin (esim. CLAUDE.md siinä kansiossa, jossa selvitys ajetaan,
tai vientitiedoston mukana kulkeva ohje).

## Ehdotuksia (Claude 17.12.2026, ei päätetty)

- **Tunnetut tiivisteet:** kun samaa sisältöä oleva tiedosto (sama SHA-256) tulee myöhemmin
  uudestaan, Ullakko näyttää vanhan selityksen suoraan. Selvityksistä kertyy oma pieni tietokanta.
- Vientitiedoston mukaan valmis ohje Claude Codelle (tehtävä, vastausmuoto, ajokielto), jotta
  kehittäjän ei tarvitse kirjoittaa sitä joka kerta.
- Pikanäppäimet tarkistetaan [pikanappaimet.md](pikanappaimet.md):stä ennen toteutusta.

## Avoimet kysymykset

- Tiedostojen sijainti (datakansio `%APPDATA%/Attic Workshop/Ullakko/` vai käyttäjän valitsema).
- Vastausmuodon kentät (polku + tiiviste tunnisteena, arvausluokka, selitys, lähteet).
- Mitä tehdään, jos tiedosto on siirtynyt tai muuttunut viennin jälkeen (tiiviste ei täsmää).
