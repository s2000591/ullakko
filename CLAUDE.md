# Ullakko: ohjeet koodia tai suunnitelmaa muuttavalle

Lue ennen muutoksia [docs/suunnitelma.md](docs/suunnitelma.md), erityisesti:

- **Tärkein tehtävä on selvittää, mitä tiedostot ovat.** Siivous tulee sen jälkeen.
  Ensimmäinen versio on pelkkä tunnistus (ei siirrä eikä poista mitään).
- **Ohjelma ei koskaan tee tuhoja huomaamatta:** ehdottaa, ei päätä; useamman tiedoston
  toiminnoissa esikatselu ja peruutus oletuksena; poisto vain roskakoriin; kaikki lokiin ja
  peruttavissa.
- **PAKOLLINEN SÄÄNTÖ: modulaarisuus, ei valikkojen täyttämistä.** Jokainen uusi ominaisuus
  menee moduuliin, joka on oletuksena pois päältä eikä näy mitenkään, kun se on pois.
- **PAKOLLINEN SÄÄNTÖ: toimii hyvin pelkällä näppäimistöllä.** Ydinkäyttö alusta loppuun ilman
  hiirtä; päätös yksi näppäin ja valinta siirtyy seuraavaan. Jos jokin alkaa käydä hankalaksi
  näppäimistöllä, poikkeus kirjataan suunnitelmaan perusteluineen.
- **Pikanäppäimet tarkistetaan ennen tekemisen alkamista:** [docs/pikanappaimet.md](docs/pikanappaimet.md).
- **Käyttöliittymä englanniksi**, dokumentit ja kommentit suomeksi.
- **Paikallinen:** ei verkkoyhteyksiä eikä tiedostojen lähettämistä; OneDriven pilvitiedostoja
  ei ladata. Ainoa poikkeus (kehittäjä 16.12.2026): Web search -moduuli (oletuksena pois) avaa
  käyttäjän painalluksesta (G) selaimeen haun hakusanoilla; Ullakko itse ei ota yhteyttä.
- **Työtapa:** kehittäjän ideoita ei toteuteta heti, vaan ne kirjataan
  ([docs/tiekartta.md](docs/tiekartta.md) tai aiheen tiedostoon docs/), ja toteutetaan vasta
  luvalla. Bugit saa korjata heti. Valmis versio kirjataan [docs/historia.md](docs/historia.md):hen.

- **Kehittäjän muistiinpanot:** hän kirjoittaa ideoita Kotiruudun muistioon, repoon
  `s2000591/muistio` (yksi .md per aihe juuressa; Ullakosta `ullakko.md`). Kun hän sanoo laittaneensa
  muistiinpanon tai viittaa muistioonsa, lue ne sieltä (liitä repo istuntoon ja `git pull`).
  Muistiinpanojen ideat kirjataan tiekarttaan kuten muutkin ideat.

Kaikki dokumentit ja mihin mikin kirjataan: [docs/README.md](docs/README.md).
