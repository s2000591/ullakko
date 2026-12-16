#pragma once
// Arvaukset: mitä tiedosto on. Käyttöliittymän tekstit englanniksi (docs/suunnitelma.md, Kieli).

#include <QList>
#include <QString>

enum class Arvaus {
    Installer,
    Archive,
    Receipt,
    Invoice,
    Manual,
    Article,
    Official,     // sopimukset, päätökset, viranomaisten kirjeet
    Pdf,          // muu PDF
    Screenshot,
    Image,
    Audio,
    Video,
    Document,     // Office ym.
    Text,
    Unfinished,   // keskeneräinen lataus
    Copy,
    Folder,
    Unknown,
};

enum class Varmuus { Unknown, Guess, Likely, Sure };

QString arvauksenNimi(Arvaus a);    // yksikkö: "Installer"
QString ryhmanNimi(Arvaus a);       // monikko: "Installers"
QString varmuudenNimi(Varmuus v);   // "sure", "likely", "guess"
const QList<Arvaus> &kaikkiArvaukset();   // ryhmien järjestys näkymässä
