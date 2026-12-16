# Versiohistoria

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
