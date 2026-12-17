# Tiekartta: mitä tehdään ja missä järjestyksessä

## Linjaukset

- **Tunnistus ensin** (kehittäjä 16.12.2026): ensimmäinen versio vain lukee ja näyttää arvaukset
  perusteluineen. Tunnistusta hiotaan oikeilla kansioilla ennen päätöksiä.
- Ensin omaan käyttöön, Store myöhemmin (ehkä).
- Käyttöliittymä pelkästään englanniksi.

## 1. Työn alla nyt

- v0.6.0 (päätökset: merkit ja toteutus kerralla) testattavana ([historia.md](historia.md)).
  Kehittäjä 17.12.2026: tunnistus on nyt ok, joten päätökset tehtiin seuraavaksi.

## 2. Ensimmäinen versio: tunnistus ✅ v0.1.0 (16.12.2026), hionta jatkuu

1. Runko: C++/Qt 6, Windows-käännös GitHub Actionsissa, hakuskripti `hae-ullakko.ps1`.
2. Kansion läpikäynti taustasäikeessä.
3. Tunnistimet ([tunnistus.md](tunnistus.md)): latausosoite, nimen kaavat, tyyppi ja rakenne
   (asennusohjelmat, pakatut, kuvat), PDF:n teksti, ikä.
4. Näkymä: ryhmät arvauksen mukaan, tiedostolista, tiedot ja perustelu, esikatselu.
5. Hionta: "arvaus väärin" (V) ja väärien arvausten loki.
6. Kaikki näppäimistöllä ([pikanappaimet.md](pikanappaimet.md), kohta 1).

✅ v0.2.0: käsittelytila (R), oikein-merkintä, tilasto, omat sanat ja sivustot, allekirjoitus,
MSI, Word-teksti. Välimuisti jätettiin pois (Downloadsissa alle satoja tiedostoja).

## 3. Päätökset ✅ v0.6.0 (17.12.2026), jatkuu

✅ Merkit ? / A / M / Del / K / U, toteutus kerralla (X) esikatselun kautta, kumoa (Ctrl+Z), loki
(Ctrl+L), käsitellyt piiloon (H).

Vielä tekemättä: varsinainen arkistointi (A on nyt pelkkä merkki; arkistokohteet numeroilla),
nimeäminen uudelleen (F2), kansion siirto toiselle levylle, roskakorista palautus silloin, kun
Windows ei kerro tiedoston paikkaa roskakorissa (nyt ohje palauttaa käsin).

## 4. Muutosjono (uudet ideat)

### Ideat 16.12.2026 (kirjattu, ei toteutuslupaa)

- **Oppiminen päätöksistä** (moduuli Oppiminen): säännöt syntyvät itsestään.
- **Dev-kansion siivous** (moduuli Dev-kansio): pushatut kloonit, build-kansiot.
- **"Avaa Lipastossa"** kuville (moduuli Lipasto-silta).
- **Kaksoiskappaleet** (moduuli Kaksoiskappaleet).
- **Tekoälytunnistus** valinnaisena moduulina (ei alkuun; erillinen päätös).
- ~~Teemat~~ **tehty v0.3.0** (teemamoottori yhteinen Kotiruudun kanssa). Jatko: värien muokkaus /
  oma teema asetuksista (yhdessä Kotiruudun kanssa).
- ~~Hae verkosta~~ **tehty v0.4.0** moduulina Web search (kehittäjän muistiinpano ullakko.md;
  "Voit tehdä g haun ullakkoon" 16.12.2026). Jatkoideoita: hakukoneen valinta, haku myös
  latausosoitteen palvelimella.
- ~~Pikanäppäinpaneeli~~ **tehty v0.6.0** moduulina Shortcut panel (kehittäjä 17.12.2026: ei
  pysyvästi näkyvä, mutta tarvitsee sitä ainakin aluksi). Alkuperäinen idea (kehittäjä 16.12.2026): oikeaan palkkiin pieni ikkuna, jossa ainakin
  tärkeimmät näppäinkomennot. Ehdotus: tiedot ja esikatselu -paneelin alareunaan tiivis lista
  (Enter, W, R, Space, Ctrl+F …), joka seuraa tilaa (lista / käsittelytila); piilotettavissa.
  Pakollisen modulaarisuussäännön kanssa ristiriidassa vain, jos se on oletuksena näkyvissä:
  päätettävä, onko se moduuli vai pysyvä apu (näppäimistösääntö puoltaa näkyvää).

### Ideat 17.12.2026 (kirjattu, ei toteutuslupaa)

- **Claude-selvitys** (moduuli Claude-selvitys): Ullakko vie epäselvät tiedostot (esim. sekavat
  exet) listaksi, Claude Code selvittää ne ja kirjoittaa vastaukset, jotka Ullakko tuo
  tunnistuksiksi selityksineen. Ullakko itse ei ota yhteyttä mihinkään. Tarkemmin:
  [claude-selvitys.md](claude-selvitys.md).
