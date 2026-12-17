# Suunnitelma (luonnos 16.12.2026)

Ullakko on työnimi; nimi harkitaan uudelleen, jos ohjelma julkaistaan (kehittäjä 16.12.2026).

## Identiteetti ja tavoite (16.12.2026)

Kehittäjä on kokeillut erilaisia tiedostonhallintaohjelmia, mutta **mikään ei auttanut
selvittämään, mitä tiedostot ovat.** Se on Ullakon tärkein tehtävä. Siivoaminen tulee vasta
sen jälkeen.

Ullakko on **päätösapuri**: se käy kansion läpi, kertoo jokaisesta tiedostosta arvauksensa
(mikä se on, mistä se tuli) **perusteluineen** ja ehdotuksen (poista, arkistoi minne, jätä), ja
käyttäjä päättää nopeasti, pelkällä näppäimistöllä. Säännöt syntyvät päätöksistä.

Olemassa olevien ohjelmien aukko:

- Tilan näyttäjät (WizTree, WinDirStat) kertovat koon, eivät mitä tiedosto on.
- Sääntöohjelmat (DropIt, File Juggler; Macilla Hazel) vaativat, että säännöt kirjoitetaan
  etukäteen. Sotkun edessä ei vielä tiedä, mitä sääntöjä tarvitaan.
- Windowsin Storage Sense poistaa vanhat lataukset päivämäärän perusteella sokkona.

Täysin oma ohjelma (ei Lipaston moduuli). Ensin omaan käyttöön, mahdollisesti Microsoft
Storeen (kehittäjä 16.12.2026: "ehkä jopa").

## Kohteet

1. **Downloads-kansio** (ja muut latauskansiot): perusohjelma.
2. **PDF-kasa:** laskut, kuitit, ohjekirjat, artikkelit omiin paikkoihinsa: perusohjelma
   (tunnistus), kohdekansiot käyttäjän valittavissa.
3. **Dev-kansio** (esim. `C:\dev`): oma moduuli.

Tunnistuksen säännöt ja sanalistat: [tunnistus.md](tunnistus.md).

## Työtapa (kehittäjä 16.12.2026, sama kuin Lipastossa)

- Kehittäjän ideoita **ei toteuteta heti**, vaan ne kirjataan muutosjonoon
  ([tiekartta.md](tiekartta.md), kohta 4) tai aiheen omaan tiedostoon. Toteutetaan vasta luvalla.
  Bugit voi korjata heti.
- Valmis versio kirjataan [historia.md](historia.md):hen.
- **Pikanäppäimet tarkistetaan ennen tekemisen alkamista:** [pikanappaimet.md](pikanappaimet.md).

## Periaate: ohjelma ei koskaan tee tuhoja huomaamatta

Sama kuin Lipastossa, ja Ullakossa vielä tärkeämpi, koska koko ohjelma käsittelee poistoja.

- Ohjelma **ehdottaa, ei päätä:** tunnistukset ja ehdotukset näytetään, käyttäjä hyväksyy.
  Mitään ei tehdä automaattisesti taustalla.
- Jokainen toiminto, joka koskee **useampaa tiedostoa tai kansiota** (koko ryhmän ehdotuksen
  hyväksyntä, kansion poisto, dev-kansion siivous), näyttää ensin **esikatselun**:
  selkokielinen yhteenveto ja lista jokaisesta muutoksesta (siirrettävät, poistettavat, luotavat
  kansiot, nimiristiriidat ja niiden ratkaisu). **Peruutus on aina oletus**; hyväksyntä vaatii
  oman näppäimen.
- **Ensin merkit, sitten kerralla** (kehittäjä 17.12.2026, v0.6.0): päätösnäppäin vain merkitsee
  tiedoston. Roskakoriin ja siirrot tehdään vasta X:llä, esikatselun kautta, peruutus oletuksena.
  Ilmoitus kertoo mitä tapahtui ja **Kumoa** (Ctrl+Z) on aina tarjolla (myös merkinnöille).
  Merkit: **?** mietitään myöhemmin (oma ryhmä, ei piiloteta), **A** odottaa arkistointia (pelkkä
  merkki, ei vielä toimintoa), **M** siirto valittuun kansioon, **Del** roskakoriin, **K** säilytä.
- **Poistot vain roskakoriin.** Jos roskakoria ei ole (verkkolevy), poisto estetään ja kerrotaan
  syy. Kansio poistetaan vasta, kun se on todistetusti tyhjä.
- **Kaikki tiedostotoiminnot lokiin** (mitä, mistä, minne, milloin, millä perusteella), josta
  voi perua myös vanhempia toimintoja.
- Dev-kansiossa repokloonia ei ehdoteta poistettavaksi, jos siinä on yksikin commitoimaton
  muutos, pushaamaton commit tai haara, stash tai seuraamaton tiedosto (ks.
  [rajatapaukset.md](rajatapaukset.md)).
- **Paikallinen:** ei verkkoyhteyksiä, tiedostoja ei lähetetä mihinkään. Tunnistus ei saa
  ladata OneDriven "vain pilvessä" -tiedostoja koneelle.

## PAKOLLINEN SÄÄNTÖ: modulaarisuus, ei valikkojen täyttämistä (sama kuin Lipastossa)

Ideoita tulee koko ajan lisää. Jokaista uutta ominaisuutta koskee tämä sääntö, eikä siitä
poiketa ilman kehittäjän erillistä päätöstä:

1. **Perusohjelma pysyy pienenä:** kansion läpikäynti, tunnistus perusteluineen, päätökset
   (poista, arkistoi, jätä, myöhemmin), kumoa ja loki. Kaikki muu menee moduuliin.
2. **Jokainen uusi ominaisuus kuuluu johonkin moduuliin**, ja moduuli on oletuksena pois päältä.
   Kun moduuli on pois, siitä ei näy mitään: ei valikkorivejä, ei nappeja, ei sarakkeita,
   ei asetussivua, ei pikanäppäimiä.
3. **Moduuli ei muuta perusohjelman koodia**, vaan rekisteröi toimintonsa toimintorekisteriin
   ja tunnistimensa tunnistusrajapintaan. Jos ominaisuus vaatii perusohjelman muokkaamista,
   ensin laajennetaan rajapintaa.
4. **Valikoilla on kokoraja:** oikean napin valikon päätasolla enintään noin 10 riviä; moduulin
   toiminnot yhden alivalikon alle. Harvoin käytetyt vain komentopaletista (Ctrl+K).
5. **Ei uusia nappeja yläpalkkiin** ilman kehittäjän päätöstä.
6. **Jokaisen idean kirjauksessa kerrotaan, mihin moduuliin se kuuluu** ja missä se näkyy.
7. **Tarkistus ennen toteutusta:** näkyykö tästä mitään käyttäjälle, joka ei ole ottanut
   moduulia käyttöön? Jos näkyy, toteutus on väärin.

### Moduulit (ehdotus)

| Moduuli | Sisältö |
|---|---|
| Dev-kansio | Repokloonien tila (pushattu?), build-kansiot, välimuistit, vanhat paketit, koot |
| Oppiminen | Säännöt syntyvät päätöksistä; näkyvät ja muokattavissa |
| Lipasto-silta | "Avaa Lipastossa" kuville |
| Kaksoiskappaleet | Sama sisältö eri nimellä (tiiviste) |
| Tekoälytunnistus | Valinnainen, ei alkuun; erillinen päätös (tietosuoja, kulut) |
| **Shortcut panel** ✅ v0.6.0 | Tärkeimmät näppäimet tiedot ja esikatselu -paneelin alla (kehittäjä 17.12.2026: "ei tarvitse olla pysyvästi näkyvä, mutta tarvitsen sitä ainakin aluksi"). |
| **Web search** ✅ v0.4.0 | G hakee valitun tiedoston verkosta selaimessa: exeistä ja MSI:stä versiotietojen tuote ja valmistaja, muuten tiedostonimi. Näkyy päällä ollessaan Guess-valikossa (ja F1, Ctrl+K). |

**Moduulien kytkentä (v0.4.0):** View > Modules… (myös Ctrl+K). Lista, Space kytkee, Enter
hyväksyy. Asetukset `modules/<id>` (QSettings). Rekisteri `src/moduulit.*`; moduulin toiminnot
lisätään valikkoon vain, kun moduuli on päällä (`Paaikkuna::paivitaModuulit`), joten pois
päältä ei näy mitään, ei myöskään pikanäppäintä.

**Paikallinen-linjauksen tarkennus (kehittäjä 16.12.2026):** Web search on ainoa verkkoon
liittyvä toiminto. Ullakko ei itse ota yhteyttä eikä lähetä tiedostoa: se antaa selaimelle
Googlen hakuosoitteen hakusanoilla (tiedostonimi, tuote, valmistaja), ja vain käyttäjän
painalluksesta.

## PAKOLLINEN SÄÄNTÖ: toimii hyvin pelkällä näppäimistöllä (kehittäjä 16.12.2026)

Ullakon käyttö on toistoa: katso arvaus, päätä, seuraava. Sen pitää sujua ilman hiirtä.

**Tarkennus (kehittäjä 16.12.2026):** ihan kaikkea ei välttämättä tarvitse tehdä
näppäimistöllä, jos se alkaa käydä hankalaksi; seurataan tilannetta. Tavoite on edelleen, että
ydinkäyttö (läpikäynti, arvausten tarkastelu, päätökset) sujuu kokonaan näppäimistöllä.
Poikkeus (esim. harvoin käytetty asetus) kirjataan tähän perusteluineen.

Poikkeukset: (ei vielä)

1. **Jokainen toiminto on tehtävissä näppäimistöllä.** Ei yhtään vain hiirellä toimivaa
   toimintoa, valintaa tai asetusta. Hiiri on lisä, ei vaatimus.
2. **Päätös on yksi näppäin**, ja sen jälkeen valinta siirtyy automaattisesti **seuraavaan
   käsittelemättömään** tiedostoon. Ydinsilmukka: lue arvaus → Enter (hyväksy ehdotus) tai
   päätösnäppäin → seuraava.
3. **Kohdistus näkyy aina selvästi** (myös teemoissa), ja Tab-järjestys on looginen:
   kansiot → tiedostolista → tiedot ja perustelu.
4. **Pikanäppäin näkyy** jokaisen napin tooltipissä ja valikkorivillä, ja F1 / ? näyttää listan.
5. **Komentopaletti** (Ctrl+K): kaikki toiminnot nimellä haettavissa.
6. **Listoissa kirjoittamalla hyppää** (type-ahead) ja suodatus aukeaa Ctrl+F:llä.
7. **Dialogit:** järkevä oletuskohdistus, Esc peruu aina. Monen tiedoston esikatselussa
   peruutus on oletus (periaate "ei tuhoja"), hyväksyntä omalla näppäimellä.
8. **Valinnat näppäimistöllä:** Shift+nuolet, Ctrl+A, ja ryhmän valinta yhdellä näppäimellä.
9. **Arkistokohteet numeroilla:** ehdotetut ja viimeksi käytetyt kohdekansiot saavat
   numerot 1–9, jolloin arkistointi minne tahansa on kaksi näppäintä (A, numero).
10. **Tarkistus ennen toteutusta:** voiko uuden ominaisuuden käyttää alusta loppuun koskematta
    hiireen? Jos ei, toteutus on väärin.

Näppäimet: [pikanappaimet.md](pikanappaimet.md).

## Periaate: ominaisuuksien opastus (sama kuin Lipastossa)

Ei piiloteta help-tiedostoon, mutta ei hypitä silmille. Kerrokset kevyimmästä alkaen:

1. **Itsestään selvä käytös** (tutut tavat: Del, F2, Ctrl+Z, Enter).
2. **Tooltipit** pikanäppäimineen.
3. **Tilanteeseen sidottu vihje kerran**, katoaa itsestään; asetus "Näytä vinkit" pois kokonaan.
4. **Tyhjät tilat opastavat** ("Valitse kansio, jonka haluat käydä läpi").
5. **Komentopaletti** (Ctrl+K).
6. **F1 / ?**: pikanäppäinlista.
7. **Mitä uutta** päivityksen jälkeen: kerran, lyhyesti, ohitettavissa.
8. **Tutoriaali moduuleille, joilla on oma logiikka** (esim. Dev-kansio, Oppiminen).

## Sanasto (kommunikointia varten)

- **Arvaus:** mitä Ullakko luulee tiedoston olevan (esim. "kuitti", "asennusohjelma").
- **Perustelu:** miksi se arvaa niin ("ladattu sivulta thomann.de", "tekstissä 'eräpäivä'").
- **Ehdotus:** mitä Ullakko ehdottaa tehtäväksi (poista / arkistoi kansioon X / jätä).
- **Päätös:** käyttäjän valinta. Ehdotus ei ole koskaan päätös.
- **Käsittelemätön:** tiedosto, josta ei ole vielä päätöstä (myös "myöhemmin" on päätös, joka
  piilottaa tiedoston, kunnes sen palauttaa).
- **Arkisto:** kohdekansio, johon tiedosto siirretään säilöön.

## Ikkunan rakenne (päätös 16.12.2026)

Kaksi näkymää: **lista** on oletus, ja **käsittelytila** (yksi tiedosto kerrallaan isona
korttina, kuten sähköpostin läpikäynti) avautuu listasta valitulle ryhmälle. Lista näyttää
kokonaisuuden, kortit auttavat pääsemään sen läpi.

- **Ylhäällä:** yhden rivin yhteenveto, esim. "412 files, 6.2 GB: 38 installers (25 already
  installed), 51 PDFs, 12 unfinished downloads, 40 unknown".
- **Listarivi on kaksirivinen:** nimen alla himmeämpänä arvaus ja perustelu, ettei silmän
  tarvitse hyppiä tietopaneeliin.
- **Käsitellyt tiedostot:** piilotus päälle/pois optiolla ja pikanäppäimellä (H)
  (kehittäjä 16.12.2026).
- **Vasen:** kansiot, joita käydään läpi (Downloads oletuksena), ja ryhmät arvauksen mukaan
  (Asennusohjelmat, Pakatut, Kuitit, Laskut, Ohjekirjat, Kuvat, Kopiot, Keskeneräiset, Tuntematon)
  lukumäärineen.
- **Keski:** tiedostolista: nimi, arvaus, ehdotus, koko, ikä. Käsitellyt himmennettyinä tai
  piilossa.
- **Oikea (piilotettavissa):** valitun tiedoston tiedot: perustelu, latausosoite, esikatselu (PDF:n ensimmäinen
  sivu, kuvan pikkukuva, tekstin alku), päätösnapit pikanäppäimineen.
- **Alhaalla:** viimeisin toiminto ja Kumoa.

## Testilista jokaiseen buildiin (Windows)

- Päätös + Ctrl+Z jokaiselle päätöstyypille; useamman tiedoston päätös esikatselun kautta.
- Poisto menee roskakoriin; verkkolevyllä poisto estetään.
- Koko läpikäynti alusta loppuun ilman hiirtä.
- Ääkköset, välilyönnit ja pitkät polut.
- OneDrive-kansio, jossa osa tiedostoista vain pilvessä: ei latauksia taustalla.
- Tiedosto auki toisessa ohjelmassa: selkeä ilmoitus, ei kaatumista.

## Tekniikka

C++ ja Qt 6 (Widgets), vain Windows, kuten Lipasto ja Vihko. Käännös GitHub Actionsissa,
hakuskripti `scripts/hae-ullakko.ps1` Lipaston mallilla. PDF:n teksti Qt PDF -moduulilla.
Lipaston kokemus Storesta (MSIX, runFullTrust, sertifiointilista) käytettävissä; runFullTrust
tarvitaan, koska Ullakko lukee latausosoitteet (vaihtoehtoiset tietovirrat) ja siirtää
tiedostoja minne tahansa.

## Ensimmäinen versio: pelkkä tunnistus (päätös 16.12.2026)

Kehittäjä 16.12.2026: "Tunnistus riittää aluksi, hiotaan sitä ensin vähän." Ensimmäinen versio
**ei siirrä eikä poista mitään**: se käy kansion läpi ja näyttää jokaisesta tiedostosta arvauksen
ja perustelun. Tunnistusta hiotaan oikeilla kansioilla, kunnes arvaukset osuvat. Päätökset
(poista, arkistoi, jätä, myöhemmin) tulevat vasta sen jälkeen.

Tästä seuraa myös, että ensimmäinen versio on turvallinen kokeilla millä tahansa kansiolla:
se vain lukee.

## Kieli (päätös 16.12.2026)

Käyttöliittymä **pelkästään englanniksi** (myös omaan käyttöön), jotta julkaisuun ei tarvita
käännöstä. Dokumentit ja koodin kommentit suomeksi kuten muissa projekteissa.
Huom. tunnistuksen sanalistat ovat silti suomeksi ja englanniksi, koska tiedostot ovat
molemmilla kielillä.

## Ulkoasu ja teemat (kehittäjä 16.12.2026)

**Teemat v0.3.0** (kehittäjä 16.12.2026: "tee teemat ullakkoon"). Teemamoottori `src/teemat.*` on
**yhteinen Kotiruudun ja Vihkon kanssa** (sama tiedosto kaikissa, sama teemaluettelo v0.5.0:sta; muutos kaikkiin).
Ullakon omat roolit (`Varit`, rivi.cpp) lasketaan teeman rooleista: varma = Onnistui,
todennäköinen = Linkki, arvaus = Käynnissä, korjattu = Virheen ja Linkin välinen violetti.
Toissijainen teksti ja valinnan tausta mukautuvat kontrastiin. Testi teematLuettaviaUllakossa
tarkistaa jokaisen teeman. Oletus System (seuraa Windowsia), asetus tallentuu ("theme").
Ctrl+T kiertää Light / Dark / System, Ctrl+Shift+T avaa valitsimen; molemmat View-valikossa ja
komentopaletissa. Uusia värejä ei kovakoodata.

## Avoimet kysymykset

- Arkiston oletusrakenne (esim. `Arkisto\Kuitit\2026`) vai käyttäjä valitsee aina?
