# Versiohistoria

## v0.6.0 (17.12.2026): päätökset — ensin merkit, sitten kerralla

Kehittäjä 17.12.2026: "tunnistus näyttää olevan ihan ok, nyt haluaisin siihen seuraavaksi sen
siivoustoiminnon". Valinnat: ensin merkit ja toteutus kerralla esikatselun kautta, ? merkitsee
(ohje vain F1), ?-merkityt omana ryhmänään, A on pelkkä merkki.

- **Merkit:** **?** think about it, **A** to archive, **M** move to folder…, **Del** to trash,
  **K** keep, **U** clear. Valinta siirtyy seuraavaan. Merkki näkyy listan rivillä, tiedot-paneelissa
  ja kortissa; vasemmassa palkissa DECISIONS-ryhmät (arvausryhmien numerot eivät muutu).
  Yhteenvedossa "Marked: … — X applies N". Merkit säilyvät (`marks.json` datakansiossa).
- **M:** viimeksi käytetyt kohdekansiot 1–9, 0 = toinen kansio (kansiovalitsin).
- **X (Apply marks):** esikatselu listaa jokaisen muutoksen ja nimiristiriidan ratkaisun
  ("lasku (2).pdf", ei koskaan ylikirjoitusta). **Peruutus on oletus** (Enter/Esc), Alt+A tekee.
  Vain roskakoriin, ei lopullista poistoa; jos roskakoria ei ole (verkkolevy), tiedosto jää paikalleen
  ja syy kerrotaan. ?, A ja K eivät koske tiedostoihin.
- **Ctrl+Z:** kumoaa viimeisimmän merkinnän tai koko toteutuksen (siirrot ja roskakorista takaisin,
  jos Windows kertoo paikan; muuten ohje palauttaa käsin). Merkit palaavat mukana.
- **Ctrl+L:** loki tehdyistä toiminnoista (`actions.jsonl`, myös kumoamiset ja epäonnistumiset).
- **H:** käsitellyt piiloon (? jää näkyviin), muistetaan.
- **Shortcut panel -moduuli** (oletuksena pois, View > Modules…): tärkeimmät näppäimet tiedot-paneelin alla.
- Ydin: `src/merkit.*` (merkit, tallennus, siirto, roskakori, palautus, loki).
- Testit: merkitTallessa, siirtoEiYlikirjoita, paatoksetJaKumous. Kuvaustyökalu: `KUVAA_MERKIT=1`.

## v0.5.0 (16.12.2026): yhteinen teemaluettelo

- Yhteinen teemaluettelo (kehittäjä 16.12.2026: "yhteinen teemaluettelo ok, hyvä idea"): samat teemat Ullakossa, Kotiruudussa ja Vihkossa (src/teemat.* yhteinen tiedosto).
  Vihkosta uudet teemat 80s Neon, CGA ja Nakkikioski (Ctrl+Shift+T).

## v0.4.0 (16.12.2026): Web search -moduuli ja moduulien kytkentä

- Kehittäjän muistiinpano (ullakko.md): "mahdollisuus googlata jotain tiedostoa tai esim. jos
  on exejä, jos ei heti selviä, mikä se ohjelma on". **G** avaa selaimeen Googlen haun: exeistä
  ja MSI:stä versiotietojen tuote lainausmerkeissä ja valmistaja, lisäksi tiedostonimi.
- Ensimmäinen moduuli: Web search, oletuksena pois. **View > Modules…** (myös Ctrl+K) kytkee
  moduulit (Space, Enter). Pois päältä toimintoa tai G:tä ei ole lainkaan.
- Paikallinen-linjaus tarkennettu: Ullakko itse ei ota verkkoyhteyttä, vain selain hakee.
- Testit: verkkohakuLause, verkkohakuModuuli.

## v0.3.0 (16.12.2026): teemat

- Kehittäjä: "tee teemat ullakkoon". Teemamoottori on yhteinen Kotiruudun kanssa (src/teemat.*):
  Light, Dark, Paper, Solarized Light, Solarized Dark, Nord, C64, Amber (VT220), Green phosphor
  ja System (oletus, seuraa Windowsia).
- **Ctrl+T** kiertää Light / Dark / System, **Ctrl+Shift+T** avaa teemavalitsimen (nuolet
  esikatselevat, Enter pitää, Esc palauttaa). View-valikossa ja komentopaletissa (Ctrl+K).
- Listan rivien, arvausten, kohdistuksen ja tiedot-paneelin värit tulevat teemasta.
  Toissijainen teksti ja valinnan tausta mukautuvat, jotta kontrasti riittää (Solarized).
- Testit: teematLuettaviaUllakossa (kontrastit joka teemassa), teemavalitsinNappaimistolla.
  Kuvaustyökalu kuvaa: teema ympäristömuuttujasta KUVAA_TEEMA.

## Korjaus (16.12.2026, ilta): tumma teema

- **Tekstit näkyvät tummalla teemalla:** listan rivit, tiedot ja esikatselu -paneelin otsikot ja
  arvaukset sekä yhteenvedon tarkistusrivi käyttivät vaalean teeman kiinteitä värejä, jotka
  katosivat Windowsin tumman tilan tummaa taustaa vasten. Värit valitaan nyt paletin mukaan
  (vaalea tai tumma sarja, `varit()` rivi.cpp:ssä). Testi: tummaTeemaLuettava.

## v0.2.0 (16.12.2026): hionnan työkalut

- **Oikein-merkintä:** Enter = arvaus oikein (lista ja kortti), valinta siirtyy seuraavaan.
  W = väärin (kuten ennen); jos W:ssä valitsee saman kuin arvaus, se lasketaan oikeaksi.
  Arviot lokiin (`corrections.jsonl`, kenttä `verdict`), uusin voittaa, säilyvät uudessa
  läpikäynnissä (oikein-merkintä vain, jos arvaus on yhä sama).
- **Käsittelytila (R):** yksi tiedosto kerrallaan isona korttina esikatseluineen; Enter / W /
  ← → / PgUp PgDn / Esc. Otsikossa "9 / 20 in Invoices · 4 checked".
- **Tilasto:** yhteenvedon toisella rivillä "Checked 4 of 20 · 100 % right · 0 wrong";
  Ctrl+I näyttää taulukon arvauksittain (tiedostoja, oikein, väärin, tarkistamatta, osuma-%).
- **Omat sanat ja sivustot** (Ctrl+E): `rules.json` datakansiossa (luodaan pohjasta), lisätään
  sisäänrakennettuihin; F5 ottaa käyttöön. Rikkinäisestä tiedostosta varoitus, silloin vain
  sisäänrakennetut.
- **Uudet vihjeet:** exen ja MSI:n **digitaalinen allekirjoitus** ("Digitally signed by …"),
  **MSI-paketin tuotenimi** (myös jo asennetun tunnistukseen), **Word- ja ODT-tiedostojen teksti**
  (samat sanalistat kuin PDF:ssä; kuitit ja laskut .docx-muodossa).
- Testit: tunnistus 12, ikkuna 3 (Enter, käsittelytila, säilyvyys).

## v0.1.0 (16.12.2026): tunnistus

Ensimmäinen versio: **vain katsoo, ei siirrä eikä poista mitään.**

- Kansion läpikäynti taustalla (oletus Downloads, viimeisin muistetaan), tulokset näkyvät sitä
  mukaa.
- **Tunnistimet** ([tunnistus.md](tunnistus.md)): latausosoite (Zone.Identifier) ja sivustoryhmät,
  nimen kaavat (asennusohjelmat, kuvakaappaukset, kamerakuvat, kopiot, keskeneräiset lataukset,
  laskut/kuitit/ohjeet nimessä, arXiv), tyyppi (pakatut, toimistotiedostot, ääni, video, kuvat,
  teksti), **jo asennettu ohjelma** (Windowsin rekisteri, exen versiotiedot), **jo purettu
  paketti**, zipin sisältö (pluginit, ääni, fontit…), kuvan koko (näytön kokoinen →
  kuvakaappaus), **PDF:n teksti** (lasku, kuitti, ohje, artikkeli, sopimus/päätös), kopion
  alkuperäinen samalla koolla, pilvitiedostoja ei lueta.
- Jokaisella arvauksella **varmuus** (sure / likely / guess / unknown) ja **perustelut**;
  ristiriita näytetään ("Could also be: …").
- **Näkymä:** yhteenveto ylhäällä, ryhmät lukumäärineen (1–9), kaksirivinen lista (arvaus ja
  perustelu nimen alla), tiedot ja esikatselu (PDF:n ensimmäinen sivu, kuva, zipin sisältö,
  tekstin alku).
- **Hionta:** W = arvaus väärin → valitse oikea; korjaukset tallentuvat paikallisesti
  (`%APPDATA%/Attic Workshop/Ullakko/corrections.jsonl`) ja säilyvät uudessa läpikäynnissä.
- **Näppäimistö:** kaikki yllä näppäimillä ([pikanappaimet.md](pikanappaimet.md)), komentopaletti
  Ctrl+K, näppäinlista F1 / ?.
- Käyttöliittymä englanniksi. Yksi vaalea ulkoasu (Fusion); värit roolien kautta teemoja varten.
