#pragma once

#include "havainto.h"

#include <QFutureWatcher>
#include <QHash>
#include <QMainWindow>

class Esikatselu;
class Havaintomalli;
class QLabel;
class QLineEdit;
class QListView;
class QListWidget;
class QSplitter;
class Suodatin;

class Paaikkuna : public QMainWindow {
    Q_OBJECT
public:
    explicit Paaikkuna(QWidget *parent = nullptr);
    ~Paaikkuna() override;
    void kayLapi(const QString &kansio);   // tunnistus taustalla, tulokset sitä mukaa
    bool valmis() const;                   // läpikäynti päättynyt (testit, kuvat)

protected:
    void closeEvent(QCloseEvent *e) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void valitseKansio();
    void paivitaRyhmat();
    void paivitaYhteenveto();
    void valintaMuuttui();
    const Havainto *valittu(int *rivi = nullptr) const;
    void avaaTiedosto();
    void naytaKansiossa();
    void vaaraArvaus();          // W
    void naytaSuodatus();        // Ctrl+F
    void naytaNappaimet();       // F1, ?
    void naytaPaletti();         // Ctrl+K
    void lataaKorjaukset();
    void kirjaaKorjaus(const Havainto &h, Arvaus oikea);

    QString kansio_;
    Havaintomalli *malli_;
    Suodatin *suodatin_;
    QListWidget *ryhmat_;
    QListView *lista_;
    QLineEdit *haku_;
    Esikatselu *esikatselu_;
    QSplitter *jako_;
    QLabel *yhteenveto_;
    QFutureWatcher<Havainto> vahti_;
    int odotettu_ = 0;
    bool automaattinen_ = true;   // valinta on ohjelman asettama (palautetaan alkuun läpikäynnin jälkeen)
    bool asetetaan_ = false;
    QHash<QString, Arvaus> korjaukset_;   // polku → käyttäjän oikea arvaus (lokista)
};
