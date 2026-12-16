# Ullakko: suunnitelma

Luonnos 16.12.2026. Nimi on työnimi; harkitaan uudelleen, jos ohjelma julkaistaan.

## Miksi

Kehittäjä on kokeillut erilaisia tiedostonhallintaohjelmia, mutta **mikään ei auttanut
selvittämään, mitä tiedostot ovat.** Se on Ullakon tärkein tehtävä. Siivoaminen tulee vasta sen
jälkeen.

Olemassa olevien ohjelmien aukko:

- Tilan näyttäjät (WizTree, WinDirStat) kertovat koon, eivät mitä tiedosto on.
- Sääntöohjelmat (DropIt, File Juggler; Macilla Hazel) vaativat, että säännöt kirjoitetaan
  etukäteen. Sotkun edessä ei vielä tiedä, mitä sääntöjä tarvitaan.
- Windowsin Storage Sense poistaa vanhat lataukset päivämäärän perusteella sokkona.

Ullakko on **päätösapuri**: se käy kansion läpi, kertoo jokaisesta tiedostosta arvauksensa
(mikä se on, mistä se tuli) ja ehdotuksen (poista, arkistoi minne, jätä), ja käyttäjä päättää
nopeasti. Säännöt syntyvät päätöksistä.

## Kohteet

1. **Downloads-kansio** (ja muut latauskansiot).
2. **PDF-kasa:** laskut, kuitit, ohjekirjat, artikkelit omiin paikkoihinsa.
3. **Dev-kansio** (esim. `C:\dev`): repokloonit, build-kansiot, vanhat paketit.

## Tunnistus (alkuun ilman tekoälyä)

Kehittäjä 16.12.2026: alkuun riittää nimen ja tekstin perusteella tunnistaminen. Kaikki
tapahtuu koneella; tiedostoja ei lähetetä mihinkään. Tekoäly mahdollisesti myöhemmin
valinnaisena moduulina.

- **Latausosoite:** Windowsin Zone.Identifier (Mark of the Web: HostUrl, ReferrerUrl) kertoo,
  miltä sivulta tiedosto ladattiin. Tunnetut sivustot ryhmiin (kaupat, plugin-sivustot…).
- **Tiedostonimen kaavat:** `Screenshot…`, `IMG_…` (kuvat → Lipasto), `setup`, `installer`,
  versionumerot (asennusohjelmat), `(1)`, `(2)` (kopiot), `.part`, `.crdownload`
  (keskeneräiset lataukset).
- **Asennusohjelmat:** onko ohjelma jo asennettu (asennettujen ohjelmien luettelo)?
- **Pakatut tiedostot:** onko vieressä jo samanniminen purettu kansio?
- **Kaksoiskappaleet:** sama sisältö eri nimellä (tiiviste, kuten Lipaston duplikaattihaussa).
- **PDF:n teksti** (Qt PDF): nimi, metatiedot ja ensimmäisen sivun teksti. Sanalistat suomeksi
  ja englanniksi, esim. kuitti/receipt/order → kuitti; lasku/eräpäivä/viitenumero/IBAN → lasku;
  käyttöohje/manual/safety instructions → ohjekirja; arXiv/abstract/doi → artikkeli.
  Sanalistoja kasvatetaan, kun arvaus menee väärin.
- **Ikä ja käyttö:** milloin ladattu, milloin viimeksi avattu.

## Dev-kansio

- Repokloonit: onko kaikki commitoitu ja pushattu? Jos on, kloonin voi poistaa turvallisesti
  (saa aina takaisin GitHubista).
- `build`-kansiot, vanhat paketit, Pythonin välimuistit: koko näkyviin, poisto yhdellä
  päätöksellä.

## Päätökset

- **Poista** (aina roskakoriin), **arkistoi** (siirto valittuun paikkaan), **jätä**,
  **päätän myöhemmin** (ei jumiuduta epäselviin).
- Kuvat: **Avaa Lipastossa**.
- **Oppii päätöksistä:** kun samanlainen tiedosto (sama sivusto, sama tyyppi) on käsitelty
  samoin muutaman kerran, Ullakko alkaa ehdottaa sitä itse. Säännöt näkyvät ja niitä voi muokata.

## Periaatteet

- **Ei tuhoja huomaamatta:** poisto roskakoriin, siirrot peruttavissa, kaikesta loki.
- Mitään ei tehdä ilman käyttäjän hyväksyntää (ehdotus ≠ toiminto).
- Paikallinen: ei verkkoa, ei tiedostojen lähettämistä.

## Tekniikka

C++ ja Qt 6, Windows, kuten Lipasto ja Vihko. Lipaston kokemus Storesta (MSIX, runFullTrust,
sertifiointilista) käytettävissä; runFullTrust tarvitaan, koska Ullakko lukee latausosoitteet
ja siirtää tiedostoja minne tahansa.

## Julkaisu

Mahdollisesti Microsoft Storeen (kehittäjä 16.12.2026: "ehkä jopa"). Ensin omaan käyttöön.
