# Tunnistus

Ullakon tärkein osa (ks. [suunnitelma.md](suunnitelma.md)). Ensimmäinen versio on pelkkä
tunnistus, ja sitä hiotaan oikeilla kansioilla ennen päätöksiä (kehittäjä 16.12.2026).

## Periaatteet

- **Alkuun ilman tekoälyä** (kehittäjä 16.12.2026): nimi, teksti, latausosoite ja tiedoston
  rakenne riittävät. Kaikki koneella, ei verkkoa.
- **Jokaisella arvauksella on perustelu**, joka näytetään käyttäjälle selkokielisenä
  (käyttöliittymä englanniksi, esim. "Downloaded from thomann.de", "Text contains 'eräpäivä' and a reference number"). Ilman perustelua
  arvaukseen ei voi luottaa, eikä sitä voi korjata.
- **Varmuus näkyy:** varma / todennäköinen / arvaus / tuntematon. "Tuntematon" on rehellinen
  vastaus, ei virhe.
- **Useampi vihje vahvistaa:** esim. latausosoite + nimen kaava + tekstin sanat. Tunnistimet
  antavat pisteitä, ja vahvin arvaus voittaa; ristiriita näytetään.
- **Väärä arvaus on aineistoa:** käyttäjä voi merkitä arvauksen vääräksi ja kertoa oikean.
  Nämä kirjataan, jotta sääntöjä ja sanalistoja voi parantaa (hiontavaihe).
- **Ei pilvilatauksia:** OneDriven "vain pilvessä" -tiedostojen sisältöä ei lueta (se
  latautuisi koneelle); niistä käytetään vain nimeä ja metatietoja.
- Tunnistimet ovat erillisiä osia tunnistusrajapinnan takana, jotta moduulit voivat lisätä omiaan.

## Tunnistimet

### 1. Latausosoite (Zone.Identifier)

Windows tallentaa ladattuun tiedostoon vaihtoehtoiseen tietovirtaan `:Zone.Identifier`
tiedot `HostUrl` (mistä tiedosto ladattiin) ja `ReferrerUrl` (miltä sivulta). Kertoo usein heti,
mikä tiedosto on.

- Sivustoryhmät: kaupat (verkkokaupat, kuitit ja tilausvahvistukset), plugin-sivustot (KVR,
  valmistajat), ohjelmistot (GitHub-julkaisut, valmistajien sivut), viranomaiset ja pankit
  (laskut, päätökset), tiedejulkaisut (arXiv, lehdet).
- Kopioidulla tai purettua tiedostolla tietoa ei ole: perustelu kertoo sen ("ei latausosoitetta").

### 2. Tiedostonimen kaavat

| Kaava | Arvaus |
|---|---|
| `Screenshot…`, `Näyttökuva…`, `IMG_…`, `PXL_…`, `DSC…` | Kuva / kuvakaappaus |
| `setup`, `install`, `installer`, `…-x64`, `…_win64`, versionumero (`v2.1.3`, `1.0.4`) + .exe/.msi | Asennusohjelma |
| `(1)`, `(2)`, ` - Copy`, ` - Kopio` | Kopio (vertaa alkuperäiseen) |
| `.part`, `.crdownload`, `.tmp`, `.download` | Keskeneräinen lataus |
| `invoice`, `lasku`, `receipt`, `kuitti`, `order`, `tilaus` | Lasku / kuitti (vahvistetaan tekstistä) |
| `manual`, `ohje`, `guide`, `datasheet` | Ohjekirja |

### 3. Tiedostotyyppi ja rakenne

- Tyyppi sisällön mukaan (ei vain päätteen): Qt:n MIME-tunnistus.
- **Asennusohjelmat:** exen versiotiedot (valmistaja, tuotenimi). Onko ohjelma jo asennettu
  (asennettujen ohjelmien luettelo rekisteristä)? Jos on: "asennettu 3.4.2026, versio sama".
- **Pakatut** (.zip, .7z, .rar): onko vieressä samanniminen purettu kansio? Sisällön luettelo
  (zipistä ilman purkamista): esim. VST-pluginit, fontit, ohjelmat.
- **Kuvat:** mitat, EXIF (kamera vai kuvakaappaus vai verkosta).

### 4. PDF:n teksti (Qt PDF)

Otsikko- ja tekijämetatiedot sekä ensimmäisten sivujen teksti. Sanalistat suomeksi ja
englanniksi; kasvatetaan, kun arvaus menee väärin.

| Arvaus | Sanoja (esimerkkejä) |
|---|---|
| Kuitti | kuitti, receipt, order confirmation, tilausvahvistus, maksettu, paid, ALV, VAT |
| Lasku | lasku, invoice, eräpäivä, due date, viitenumero, IBAN, BIC, maksettava |
| Ohjekirja | käyttöohje, manual, user guide, safety instructions, turvallisuusohjeet, specifications |
| Artikkeli | abstract, tiivistelmä, doi:, arXiv, references, lähteet |
| Sopimus / päätös | sopimus, agreement, päätös, decision, ehdot, terms |

### 5. Ikä ja käyttö

Latauspäivä (luontiaika), viimeksi avattu, viimeksi muokattu. Ei arvaus sinänsä, mutta näkyy
perustelussa ("ladattu 2 vuotta sitten, ei avattu sen jälkeen").

### 6. Kaksoiskappaleet (moduuli)

Sama sisältö (koko + tiiviste) eri nimellä: "sama kuin Ohje.pdf".

## Hiontavaihe (ensimmäinen versio)

1. Ajetaan oikeisiin kansioihin (Downloads ensin).
2. Kehittäjä käy listan läpi ja merkitsee väärät arvaukset (W, Wrong guess) sekä oikean arvauksen.
3. Väärät arvaukset kirjataan tiedostoon (paikallisesti), josta niitä käydään läpi ja
   sääntöjä parannetaan.
4. Mittari: kuinka suuri osa tiedostoista saa oikean arvauksen, ja kuinka monta jää
   "tuntemattomaksi".
