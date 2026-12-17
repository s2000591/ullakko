#pragma once
// Oikea paneeli: valitun tiedoston arvaus, perustelut, tiedot ja esikatselu.

#include "havainto.h"

#include <QScrollArea>

class QLabel;

class Esikatselu : public QScrollArea {
    Q_OBJECT
public:
    explicit Esikatselu(QWidget *parent = nullptr);
    void nayta(const Havainto *h);   // nullptr = tyhjä
    void paivitaVarit();             // teema vaihtui

private:
    QLabel *nimi_, *merkki_, *arvaus_, *perustelut_, *tiedot_, *kuva_, *teksti_;
};
