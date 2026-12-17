# Rajatapaukset ja riskit

Tehtävälista: jokainen kohta pitää olla ratkaistu ennen kuin siihen liittyvä toiminto julkaistaan.

## Tunnistus (ensimmäinen versio)

- **OneDriven "vain pilvessä" -tiedostot:** sisällön lukeminen lataisi ne koneelle. Tunnistetaan
  tiedoston attribuuteista ja käytetään vain nimeä ja metatietoja.
- **Isot kansiot** (tuhansia tiedostoja, `node_modules`): läpikäynti taustasäikeessä,
  käyttöliittymä ei jumitu, tulokset tulevat näkyviin sitä mukaa.
- **Isot PDF:t ja rikkinäiset PDF:t:** vain ensimmäiset sivut, aikaraja; kaatuminen ei saa viedä
  koko ohjelmaa.
- **Salasanasuojatut PDF:t ja zipit:** arvaus nimen ja latausosoitteen perusteella, perustelu
  kertoo suojauksen.
- **Tiedosto muuttuu kesken** (`.crdownload` valmistuu): uusi läpikäynti F5:llä, ei kaatumista.
- **Latausosoitteeton tiedosto** (kopioitu, purettu, vanha): perustelu "ei latausosoitetta".
- **Ääkköset, välilyönnit, pitkät polut** (yli 260 merkkiä).
- **Symboliset linkit ja liitoskohdat** (junction): ei seurata (silmukat, kaksinkertaiset tiedostot).
- **Lukitut tiedostot** (auki toisessa ohjelmassa): luetaan mitä voidaan, perustelu kertoo.

## Päätökset (myöhempi versio)

- **Verkkolevyllä ei ole roskakoria:** poisto estetään ja kerrotaan syy. ✅ v0.6.0 (moveToTrash
  epäonnistuu, tiedosto jää paikalleen, syy näytetään).
- **Kansion siirto toiselle levylle:** ei vielä tuettu (v0.6.0 kertoo syyn eikä tee mitään).
- **Roskakorista palautus:** Ctrl+Z siirtää takaisin, jos Windows kertoi paikan roskakorissa;
  muuten käyttäjälle ohje palauttaa käsin. Testattava Windowsilla.
- **Nimiristiriita arkistossa:** esikatselu näyttää ratkaisun (numero perään), ei koskaan ylikirjoitusta. ✅ v0.6.0 siirrossa.
- **Siirto toiselle levylle** on kopio + poisto: varmistetaan kopio ennen poistoa.
- **Asennusohjelma, jonka ohjelma on poistettu:** ei ehdoteta poistettavaksi automaattisesti.

## Dev-kansio (moduuli)

Repokloonia **ei ehdoteta poistettavaksi**, jos siinä on yksikin:
commitoimaton muutos, seuraamaton tiedosto (joka ei ole .gitignoressa), pushaamaton commit,
paikallinen haara ilman etähaaraa, stash, tai jos etärepoa ei voi tarkistaa. Perustelu kertoo
syyn ("2 commitia pushaamatta haarassa x").

- `build`-kansio: varmistetaan, että se on build-kansio (CMakeCache.txt, .gitignore), ei
  samanniminen lähdekoodikansio.
- Git ei ole asennettu: moduuli kertoo sen eikä arvaa.

## Microsoft Store

Lipaston sertifiointilista pätee (tietosuojaseloste, runFullTrust-perustelu, puhdas
testiasennus). Lisäksi: Ullakko käsittelee käyttäjän tiedostoja ja poistoja, joten
tietosuojaselosteessa kerrotaan, että mitään ei lähetetä minnekään.
