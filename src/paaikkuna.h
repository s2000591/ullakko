#pragma once

#include "havainto.h"
#include "tunnistus.h"

#include <QFutureWatcher>
#include <QHash>
#include <QMainWindow>

class Esikatselu;
class Havaintomalli;
class QDialog;
class QAction;
class QMenu;
class QLabel;
class QLineEdit;
class QListView;
class QListWidget;
class QSplitter;
class QStackedWidget;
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
    void kirjaaArvio(const Havainto &h, Arvaus oikea);   // oikea == arvaus → "right"
    void merkitseOikein();       // Enter
    void siirry(int askel);      // seuraava / edellinen listassa
    void vaihdaKorttitila();     // R
    void paivitaKortti();
    void muokkaaSaantoja();      // Ctrl+E
    void naytaTilasto();         // Ctrl+I
public:
    void asetaTeema(const QString &id);  // käyttää ja tallentaa (QSettings "theme")
    void valitseTeema();                 // Ctrl+Shift+T: teemavalitsin (esikatselu nuolilla)
    QDialog *teemaValitsin() const { return teemaValitsin_; }  // testejä varten
    QString teema() const { return teema_; }
protected:
    void changeEvent(QEvent *e) override;
private:
    void naytaTeema(const QString &id);  // käyttää ja värittää uudelleen, ei tallenna
    QString teema_;
    bool esikatselu__ = false;
    QDialog *teemaValitsin_ = nullptr;
public:
    void valitseModuulit();              // View > Modules…: Space kytkee
    void paivitaModuulit();              // lisää / poistaa päällä olevien moduulien toiminnot
    void haeVerkosta();                  // G (Web search -moduuli)
    QDialog *moduuliValitsin() const { return moduuliValitsin_; }  // testejä varten
private:
    QDialog *moduuliValitsin_ = nullptr;
    QMenu *arvausValikko_ = nullptr;
    QAction *verkkohaku_ = nullptr;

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
    QHash<QString, int> vahvistukset_;    // polku → arvaus, jonka käyttäjä merkitsi oikeaksi
    QStackedWidget *keski_;
    QWidget *korttiSivu_;
    Esikatselu *kortti_;
    QLabel *korttiOtsikko_;
    bool paneeliNakyvissa_ = true;
};
