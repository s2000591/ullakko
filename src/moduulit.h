#pragma once
// Moduulit (v0.4.0): ensimmäinen versio moduulien rekisteristä (docs/suunnitelma.md, PAKOLLINEN
// SÄÄNTÖ: modulaarisuus). Jokainen moduuli on oletuksena pois. Päällä olevan moduulin toiminnot
// lisätään valikkoon (ja sitä kautta komentopalettiin ja F1-listaan); pois päältä ne poistetaan
// kokonaan, myös pikanäppäimet. Kytkentä: View > Modules… (myös Ctrl+K).

#include <QList>
#include <QString>

namespace moduulit {

struct Moduuli {
    QString id;      // asetuksissa: modules/<id>
    QString nimi;    // näytetään
    QString kuvaus;
};

const QList<Moduuli> &kaikki();
bool paalla(const QString &id);
void asetaPaalle(const QString &id, bool paalla);

} // namespace moduulit
