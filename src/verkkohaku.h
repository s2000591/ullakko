#pragma once
// Hae verkosta -moduulin ydin (v0.4.0): hakulause ja osoite tiedostosta. Ei verkkoyhteyttä:
// Ullakko antaa vain osoitteen selaimelle, ja vain käyttäjän painalluksesta (G).

#include "havainto.h"

#include <QUrl>

namespace verkkohaku {

QString hakulause(const Havainto &h);  // exe: "tuote" valmistaja (+ tiedostonimi); muuten tiedostonimi
QUrl osoite(const QString &hakulause);  // Googlen haku

} // namespace verkkohaku
