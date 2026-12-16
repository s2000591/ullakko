#include "paaikkuna.h"
#include "esikatselu.h"
#include "malli.h"
#include "paletti.h"
#include "rivi.h"
#include "teemat.h"
#include "moduulit.h"
#include "verkkohaku.h"
#include "tunnistus.h"
#include "versio.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QMenuBar>
#include <QProcess>
#include <QSettings>
#include <QMessageBox>
#include <QScrollBar>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent>

namespace {
QString datakansio()
{
    const QString kansio = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(kansio);
    return kansio;
}
QString korjausloki() { return datakansio() + QStringLiteral("/corrections.jsonl"); }
QString saantotiedosto() { return datakansio() + QStringLiteral("/rules.json"); }
} // namespace

Paaikkuna::Paaikkuna(QWidget *parent) : QMainWindow(parent)
{
    // Teema ennen näkymiä. Oletus System (seuraa Windowsia), kuten ennen teemamoottoria.
    teema_ = teemat::normalisoi(QSettings().value(QStringLiteral("theme"), QStringLiteral("system")).toString());
    teemat::kayta(teema_);
    malli_ = new Havaintomalli(this);
    suodatin_ = new Suodatin(this);
    suodatin_->setSourceModel(malli_);
    suodatin_->setDynamicSortFilter(true);
    suodatin_->sort(0);

    // Yläreuna: yhteenveto.
    yhteenveto_ = new QLabel;
    yhteenveto_->setWordWrap(true);
    yhteenveto_->setContentsMargins(12, 8, 12, 8);
    QFont yf = yhteenveto_->font();
    yf.setPointSizeF(yf.pointSizeF() * 1.05);
    yhteenveto_->setFont(yf);

    // Vasen: ryhmät.
    ryhmat_ = new QListWidget;
    ryhmat_->setFrameShape(QFrame::NoFrame);
    ryhmat_->installEventFilter(this);   // 1–9 valitsee ryhmän
    ryhmat_->setMinimumWidth(170);

    // Keski: suodatus + lista.
    haku_ = new QLineEdit;
    haku_->setPlaceholderText(QStringLiteral("Filter by name, guess or site  (Esc closes)"));
    haku_->setClearButtonEnabled(true);
    haku_->hide();
    haku_->installEventFilter(this);
    lista_ = new QListView;
    lista_->setModel(suodatin_);
    lista_->setItemDelegate(new Rividelegaatti(lista_));
    lista_->setFrameShape(QFrame::NoFrame);
    lista_->setUniformItemSizes(true);
    lista_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    lista_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    auto *listaSivu = new QWidget;
    auto *kl = new QVBoxLayout(listaSivu);
    kl->setContentsMargins(0, 0, 0, 0);
    kl->setSpacing(0);
    kl->addWidget(haku_);
    kl->addWidget(lista_);
    lista_->installEventFilter(this);   // Enter = arvaus oikein

    // Käsittelytila: yksi tiedosto kerrallaan isona korttina.
    korttiSivu_ = new QWidget;
    korttiSivu_->setFocusPolicy(Qt::StrongFocus);
    korttiSivu_->installEventFilter(this);
    auto *ksl = new QVBoxLayout(korttiSivu_);
    ksl->setContentsMargins(0, 0, 0, 0);
    korttiOtsikko_ = new QLabel;
    korttiOtsikko_->setContentsMargins(14, 8, 14, 4);
    kortti_ = new Esikatselu;
    kortti_->setFocusPolicy(Qt::NoFocus);
    auto *korttiOhje = new QLabel(QStringLiteral("<b>Enter</b> right · <b>W</b> wrong · <b>← →</b> previous / next · "
                                           "<b>PgUp PgDn</b> scroll · <b>Esc</b> or <b>R</b> back to list"));
    korttiOhje->setContentsMargins(14, 6, 14, 8);
    ksl->addWidget(korttiOtsikko_);
    ksl->addWidget(kortti_, 1);
    ksl->addWidget(korttiOhje);

    keski_ = new QStackedWidget;
    keski_->addWidget(listaSivu);
    keski_->addWidget(korttiSivu_);
    auto *keski = keski_;

    // Oikea: tiedot ja esikatselu.
    esikatselu_ = new Esikatselu;

    jako_ = new QSplitter;
    jako_->addWidget(ryhmat_);
    jako_->addWidget(keski);
    jako_->addWidget(esikatselu_);
    jako_->setStretchFactor(0, 0);
    jako_->setStretchFactor(1, 1);
    jako_->setStretchFactor(2, 0);
    jako_->setSizes({200, 640, 360});

    auto *keskus = new QWidget;
    auto *ul = new QVBoxLayout(keskus);
    ul->setContentsMargins(0, 0, 0, 0);
    ul->setSpacing(0);
    ul->addWidget(yhteenveto_);
    ul->addWidget(jako_, 1);
    setCentralWidget(keskus);

    // Tab-järjestys: ryhmät → (suodatus) → lista → tiedot.
    setTabOrder(ryhmat_, haku_);
    setTabOrder(haku_, lista_);
    setTabOrder(lista_, esikatselu_);

    connect(haku_, &QLineEdit::textChanged, suodatin_, &Suodatin::asetaTeksti);
    connect(ryhmat_, &QListWidget::currentRowChanged, this, [this](int r) {
        if (r < 0)
            return;
        suodatin_->asetaRyhma(ryhmat_->item(r)->data(Qt::UserRole).toInt());
        if (!lista_->currentIndex().isValid() && suodatin_->rowCount() > 0)
            lista_->setCurrentIndex(suodatin_->index(0, 0));
    });
    connect(lista_->selectionModel(), &QItemSelectionModel::currentChanged, this, &Paaikkuna::valintaMuuttui);

    // --- Toiminnot (myös komentopaletti ja F1-lista rakennetaan näistä) ---
    QMenu *tiedosto = menuBar()->addMenu(QStringLiteral("&File"));
    tiedosto->addAction(QStringLiteral("&Open folder…"), QKeySequence::Open, this, &Paaikkuna::valitseKansio);
    tiedosto->addAction(QStringLiteral("&Rescan"), QKeySequence(Qt::Key_F5), this, [this] { kayLapi(kansio_); });
    tiedosto->addSeparator();
    tiedosto->addAction(QStringLiteral("Open &file"), QKeySequence(QStringLiteral("Ctrl+Return")), this, &Paaikkuna::avaaTiedosto);
    tiedosto->addAction(QStringLiteral("&Show in folder"), QKeySequence(QStringLiteral("Ctrl+Shift+Return")), this,
                        &Paaikkuna::naytaKansiossa);
    tiedosto->addSeparator();
    tiedosto->addAction(QStringLiteral("&Quit"), QKeySequence::Quit, this, &QWidget::close);

    QMenu *arvaus = menuBar()->addMenu(QStringLiteral("&Guess"));
    QAction *oikein = arvaus->addAction(QStringLiteral("&Right guess\tEnter"), this, &Paaikkuna::merkitseOikein);
    Q_UNUSED(oikein)   // Enter käsitellään listassa ja kortissa (ei ikkunan pikanäppäin: Enter toimii dialogeissa)
    arvaus->addAction(QStringLiteral("&Wrong guess…"), QKeySequence(Qt::Key_W), this, &Paaikkuna::vaaraArvaus);
    arvaus->addAction(QStringLiteral("Re&view one by one"), QKeySequence(Qt::Key_R), this, &Paaikkuna::vaihdaKorttitila);
    arvaus->addSeparator();
    arvaus->addAction(QStringLiteral("&Filter"), QKeySequence::Find, this, &Paaikkuna::naytaSuodatus);
    arvaus->addAction(QStringLiteral("&Statistics…"), QKeySequence(QStringLiteral("Ctrl+I")), this, &Paaikkuna::naytaTilasto);
    arvausValikko_ = arvaus;
    arvaus->addSeparator();
    arvaus->addAction(QStringLiteral("&Edit words and sites…"), QKeySequence(QStringLiteral("Ctrl+E")), this,
                      &Paaikkuna::muokkaaSaantoja);

    QMenu *nakyma = menuBar()->addMenu(QStringLiteral("&View"));
    QAction *paneeli = nakyma->addAction(QStringLiteral("&Details panel"));
    paneeli->setShortcut(QKeySequence(Qt::Key_Space));
    paneeli->setCheckable(true);
    paneeli->setChecked(true);
    connect(paneeli, &QAction::toggled, this, [this](bool nakyy) {
        paneeliNakyvissa_ = nakyy;
        esikatselu_->setVisible(nakyy && keski_->currentIndex() == 0);
    });
    nakyma->addAction(QStringLiteral("&Command palette…"), QKeySequence(QStringLiteral("Ctrl+K")), this, &Paaikkuna::naytaPaletti);
    nakyma->addAction(QStringLiteral("&Modules…"), this, &Paaikkuna::valitseModuulit);
    nakyma->addSeparator();
    nakyma->addAction(QStringLiteral("&Theme: Light / Dark / System"), QKeySequence(QStringLiteral("Ctrl+T")), this,
                      [this] { asetaTeema(teemat::seuraava(teema_)); });
    nakyma->addAction(QStringLiteral("Choose t&heme…"), QKeySequence(QStringLiteral("Ctrl+Shift+T")), this, &Paaikkuna::valitseTeema);

    QMenu *ohje = menuBar()->addMenu(QStringLiteral("&Help"));
    QAction *nappaimet = ohje->addAction(QStringLiteral("&Keyboard shortcuts"), this, &Paaikkuna::naytaNappaimet);
    nappaimet->setShortcuts({QKeySequence(Qt::Key_F1), QKeySequence(QStringLiteral("?"))});
    paivitaModuulit();   // päällä olevien moduulien toiminnot (oletuksena ei mitään)

    // Läpikäynti: tulokset listaan sitä mukaa; ryhmät ja yhteenveto päivitetään harvemmin.
    auto *paivitys = new QTimer(this);
    paivitys->setSingleShot(true);
    paivitys->setInterval(150);
    connect(paivitys, &QTimer::timeout, this, [this] {
        paivitaRyhmat();
        paivitaYhteenveto();
    });
    connect(&vahti_, &QFutureWatcher<Havainto>::resultReadyAt, this, [this, paivitys](int i) {
        Havainto h = vahti_.resultAt(i);
        if (korjaukset_.contains(h.polku)) {
            h.korjattu = korjaukset_.value(h.polku) != h.arvaus;
            h.korjaus = korjaukset_.value(h.polku);
            h.vahvistettu = !h.korjattu;
        } else if (vahvistukset_.value(h.polku, -1) == int(h.arvaus)) {
            h.vahvistettu = true;   // aiempi "oikein" koskee vain samaa arvausta
        }
        malli_->lisaa(h);
        if (!lista_->currentIndex().isValid()) {
            asetetaan_ = true;
            lista_->setCurrentIndex(suodatin_->index(0, 0));
            asetetaan_ = false;
        }
        statusBar()->showMessage(QStringLiteral("Scanning… %1 / %2").arg(malli_->rowCount()).arg(odotettu_));
        if (!paivitys->isActive())
            paivitys->start();
    });
    connect(&vahti_, &QFutureWatcher<Havainto>::finished, this, [this] {
        // Tuloksia tuli sitä mukaa eri järjestyksessä: jos käyttäjä ei ole liikkunut, alkuun.
        if (automaattinen_ && suodatin_->rowCount() > 0) {
            asetetaan_ = true;
            lista_->setCurrentIndex(suodatin_->index(0, 0));
            lista_->scrollToTop();
            asetetaan_ = false;
        }
        paivitaRyhmat();
        paivitaYhteenveto();
        statusBar()->showMessage(QStringLiteral("Done. Nothing was moved or deleted: Ullakko only looks."), 8000);
    });
    connect(malli_, &QAbstractItemModel::dataChanged, this, [this] {
        paivitaRyhmat();
        paivitaYhteenveto();
    });

    lataaKorjaukset();
    QSettings s;
    restoreGeometry(s.value(QStringLiteral("window")).toByteArray());
    if (!s.contains(QStringLiteral("window")))
        resize(1200, 760);
    jako_->restoreState(s.value(QStringLiteral("splitter")).toByteArray());
    setWindowTitle(QStringLiteral("Ullakko %1").arg(QStringLiteral(ULLAKKO_VERSIO)));
}

Paaikkuna::~Paaikkuna()
{
    vahti_.cancel();
    vahti_.waitForFinished();
}

bool Paaikkuna::valmis() const
{
    return vahti_.isFinished();
}

// --- Läpikäynti ---------------------------------------------------------------------------------

void Paaikkuna::kayLapi(const QString &kansio)
{
    if (kansio.isEmpty())
        return;
    vahti_.cancel();
    vahti_.waitForFinished();
    kansio_ = kansio;
    QSettings().setValue(QStringLiteral("folder"), kansio);
    malli_->tyhjenna();
    automaattinen_ = true;
    esikatselu_->nayta(nullptr);
    setWindowTitle(QStringLiteral("%1 — Ullakko %2").arg(QDir::toNativeSeparators(kansio), QStringLiteral(ULLAKKO_VERSIO)));

    const QFileInfoList sisalto = QDir(kansio).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System);
    odotettu_ = int(sisalto.size());
    Konteksti k = rakennaKonteksti(sisalto);
    QString virhe;
    if (!lataaSaannot(saantotiedosto(), k.saannot, &virhe))
        QMessageBox::warning(this, QStringLiteral("Ullakko"),
                             QStringLiteral("Your words and sites were not used:\n%1\n\nFix the file (Ctrl+E) and press F5.").arg(virhe));
    vahti_.setFuture(QtConcurrent::mapped(sisalto, [k](const QFileInfo &f) { return tunnista(f, k); }));
    paivitaRyhmat();
    paivitaYhteenveto();
}

void Paaikkuna::valitseKansio()
{
    const QString k = QFileDialog::getExistingDirectory(this, QStringLiteral("Folder to look through"), kansio_);
    if (!k.isEmpty())
        kayLapi(k);
}

// --- Näkymä --------------------------------------------------------------------------------------

void Paaikkuna::paivitaRyhmat()
{
    QHash<int, int> maarat;
    for (const Havainto &h : malli_->kaikki())
        ++maarat[int(h.nakyva())];
    const int valittuRyhma = ryhmat_->currentItem() ? ryhmat_->currentItem()->data(Qt::UserRole).toInt() : -1;

    const QSignalBlocker esto(ryhmat_);
    ryhmat_->clear();
    auto lisaa = [this](const QString &teksti, int ryhma) {
        auto *i = new QListWidgetItem(teksti, ryhmat_);
        i->setData(Qt::UserRole, ryhma);
        // Numero 1–9 näkyy (näppäinvalinta).
        const int n = ryhmat_->count();
        i->setText(n <= 9 ? QStringLiteral("%1   %2").arg(n).arg(teksti) : QStringLiteral("     ") + teksti);
    };
    lisaa(QStringLiteral("All files (%1)").arg(malli_->rowCount()), -1);
    for (Arvaus a : kaikkiArvaukset())
        if (maarat.value(int(a)))
            lisaa(QStringLiteral("%1 (%2)").arg(ryhmanNimi(a)).arg(maarat.value(int(a))), int(a));
    for (int r = 0; r < ryhmat_->count(); ++r)
        if (ryhmat_->item(r)->data(Qt::UserRole).toInt() == valittuRyhma)
            ryhmat_->setCurrentRow(r);
    if (!ryhmat_->currentItem())
        ryhmat_->setCurrentRow(0);
}

void Paaikkuna::paivitaYhteenveto()
{
    const auto &kaikki = malli_->kaikki();
    if (kaikki.isEmpty()) {
        yhteenveto_->setText(kansio_.isEmpty() ? QStringLiteral("Choose a folder to look through (Ctrl+O).")
                                               : QStringLiteral("Looking through %1…").arg(QDir::toNativeSeparators(kansio_)));
        return;
    }
    qint64 koko = 0;
    QHash<int, int> maarat;
    int asennettu = 0;
    for (const Havainto &h : kaikki) {
        koko += h.koko;
        ++maarat[int(h.nakyva())];
        if (h.nakyva() == Arvaus::Installer && !h.tiedot.isEmpty() && h.tiedot.first().startsWith(QLatin1String("Already installed")))
            ++asennettu;
    }
    QList<Arvaus> jarjestys = kaikkiArvaukset();
    jarjestys.removeAll(Arvaus::Unknown);
    std::stable_sort(jarjestys.begin(), jarjestys.end(), [&](Arvaus a, Arvaus b) { return maarat.value(int(a)) > maarat.value(int(b)); });
    QStringList osat;
    for (Arvaus a : jarjestys.mid(0, 5)) {
        const int n = maarat.value(int(a));
        if (!n)
            continue;
        QString t = QStringLiteral("%1 %2").arg(n).arg(n == 1 ? arvauksenNimi(a).toLower() : ryhmanNimi(a).toLower());
        if (a == Arvaus::Installer && asennettu)
            t += QStringLiteral(" (%1 already installed)").arg(asennettu);
        osat.append(t);
    }
    if (maarat.value(int(Arvaus::Unknown)))
        osat.append(QStringLiteral("%1 unknown").arg(maarat.value(int(Arvaus::Unknown))));
    int oikein = 0, vaarin = 0;
    for (const Havainto &h : kaikki) {
        oikein += h.vahvistettu && !h.korjattu;
        vaarin += h.korjattu;
    }
    QString tarkistus;
    if (oikein + vaarin > 0)
        tarkistus = QStringLiteral("<br><span style='color:%1'>Checked %2 of %3 · %4 % right · %5 wrong (Ctrl+I)</span>")
                        .arg(varit().himmea.name())
                        .arg(oikein + vaarin)
                        .arg(kaikki.size())
                        .arg(qRound(100.0 * oikein / (oikein + vaarin)))
                        .arg(vaarin);
    yhteenveto_->setText(QStringLiteral("<b>%1 items · %2</b> — %3%4")
                             .arg(kaikki.size())
                             .arg(QLocale(QLocale::English).formattedDataSize(koko, 1, QLocale::DataSizeTraditionalFormat),
                                  osat.join(QStringLiteral(" · ")).toHtmlEscaped(), tarkistus));
}

const Havainto *Paaikkuna::valittu(int *rivi) const
{
    const QModelIndex i = suodatin_->mapToSource(lista_->currentIndex());
    if (!i.isValid())
        return nullptr;
    if (rivi)
        *rivi = i.row();
    return &malli_->havainto(i.row());
}

void Paaikkuna::valintaMuuttui()
{
    if (!asetetaan_)
        automaattinen_ = false;
    if (keski_->currentIndex() == 1)
        paivitaKortti();
    else
        esikatselu_->nayta(valittu());
}

// --- Toiminnot -----------------------------------------------------------------------------------

void Paaikkuna::avaaTiedosto()
{
    if (const Havainto *h = valittu())
        QDesktopServices::openUrl(QUrl::fromLocalFile(h->polku));
}

void Paaikkuna::naytaKansiossa()
{
    const Havainto *h = valittu();
    if (!h)
        return;
#ifdef Q_OS_WIN
    QProcess::startDetached(QStringLiteral("explorer.exe"), {QStringLiteral("/select,"), QDir::toNativeSeparators(h->polku)});
#else
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(h->polku).absolutePath()));
#endif
}

void Paaikkuna::naytaSuodatus()
{
    haku_->show();
    haku_->setFocus();
    haku_->selectAll();
}

void Paaikkuna::vaaraArvaus()
{
    int rivi = -1;
    const Havainto *h = valittu(&rivi);
    if (!h)
        return;
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("What is \"%1\"?").arg(h->nimi));
    auto *l = new QVBoxLayout(&d);
    l->addWidget(new QLabel(QStringLiteral("Ullakko guessed: <b>%1</b>. Choose the right one (type to jump, Enter to save):")
                                .arg(arvauksenNimi(h->arvaus).toHtmlEscaped())));
    auto *valinnat = new QListWidget;
    for (Arvaus a : kaikkiArvaukset()) {
        auto *i = new QListWidgetItem(arvauksenNimi(a), valinnat);
        i->setData(Qt::UserRole, int(a));
        if (a == h->nakyva())
            valinnat->setCurrentItem(i);
    }
    l->addWidget(valinnat);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    l->addWidget(napit);
    connect(napit, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    connect(valinnat, &QListWidget::itemActivated, &d, &QDialog::accept);
    valinnat->setFocus();
    d.resize(380, 520);
    if (d.exec() != QDialog::Accepted || !valinnat->currentItem())
        return;
    const Arvaus oikea = Arvaus(valinnat->currentItem()->data(Qt::UserRole).toInt());

    // Seuraava tiedosto talteen ennen korjausta (rivi voi siirtyä toiseen ryhmään).
    const QModelIndex seuraava = suodatin_->index(lista_->currentIndex().row() + 1, 0);
    const QModelIndex seuraavaLahde = suodatin_->mapToSource(seuraava);
    const QString nimi = h->nimi;
    kirjaaArvio(*h, oikea);
    malli_->korjaa(rivi, oikea);
    if (seuraavaLahde.isValid())
        lista_->setCurrentIndex(suodatin_->mapFromSource(seuraavaLahde));
    else if (keski_->currentIndex() == 1)
        paivitaKortti();
    statusBar()->showMessage(QStringLiteral("Saved: %1 is %2. Thanks, this helps improve the guesses.")
                                 .arg(nimi, arvauksenNimi(oikea).toLower()),
                             6000);
}

void Paaikkuna::kirjaaArvio(const Havainto &h, Arvaus oikea)
{
    // Arviot talteen hiontaa varten (docs/tunnistus.md, Hiontavaihe). Vain paikallisesti.
    const bool oikein = oikea == h.arvaus;
    if (oikein) {
        korjaukset_.remove(h.polku);
        vahvistukset_.insert(h.polku, int(h.arvaus));
    } else {
        vahvistukset_.remove(h.polku);
        korjaukset_.insert(h.polku, oikea);
    }
    QFile f(korjausloki());
    if (!f.open(QIODevice::Append | QIODevice::Text))
        return;
    QJsonObject o{
        {QStringLiteral("time"), QDateTime::currentDateTime().toString(Qt::ISODate)},
        {QStringLiteral("verdict"), oikein ? QStringLiteral("right") : QStringLiteral("wrong")},
        {QStringLiteral("path"), h.polku},
        {QStringLiteral("name"), h.nimi},
        {QStringLiteral("site"), h.lahde},
        {QStringLiteral("guess"), arvauksenNimi(h.arvaus)},
        {QStringLiteral("guessId"), int(h.arvaus)},
        {QStringLiteral("certainty"), varmuudenNimi(h.varmuus)},
        {QStringLiteral("reasons"), h.perustelut.join(QStringLiteral(" | "))},
        {QStringLiteral("details"), h.tiedot.join(QStringLiteral(" | "))},
        {QStringLiteral("correct"), arvauksenNimi(oikea)},
        {QStringLiteral("correctId"), int(oikea)},
    };
    f.write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
}

void Paaikkuna::lataaKorjaukset()
{
    QFile f(korjausloki());
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    while (!f.atEnd()) {
        const QJsonObject o = QJsonDocument::fromJson(f.readLine()).object();
        const QString polku = o.value(QStringLiteral("path")).toString();
        if (polku.isEmpty())
            continue;
        // Uusin arvio voittaa.
        if (o.value(QStringLiteral("verdict")).toString() == u"right") {
            korjaukset_.remove(polku);
            vahvistukset_.insert(polku, o.value(QStringLiteral("guessId")).toInt());
        } else {
            vahvistukset_.remove(polku);
            korjaukset_.insert(polku, Arvaus(o.value(QStringLiteral("correctId")).toInt()));
        }
    }
}

void Paaikkuna::merkitseOikein()
{
    int rivi = -1;
    const Havainto *h = valittu(&rivi);
    if (!h)
        return;
    if (!h->korjattu && !h->vahvistettu) {
        kirjaaArvio(*h, h->arvaus);
        malli_->vahvista(rivi);
    }
    siirry(1);
}

void Paaikkuna::siirry(int askel)
{
    const int r = lista_->currentIndex().row() + askel;
    if (r < 0 || r >= suodatin_->rowCount()) {
        statusBar()->showMessage(askel > 0 ? QStringLiteral("End of the list.") : QStringLiteral("Start of the list."), 3000);
        if (keski_->currentIndex() == 1)
            paivitaKortti();
        return;
    }
    lista_->setCurrentIndex(suodatin_->index(r, 0));
}

void Paaikkuna::vaihdaKorttitila()
{
    const bool korttiin = keski_->currentIndex() == 0;
    if (korttiin && suodatin_->rowCount() == 0)
        return;
    keski_->setCurrentIndex(korttiin ? 1 : 0);
    esikatselu_->setVisible(!korttiin && paneeliNakyvissa_);
    if (korttiin) {
        if (!lista_->currentIndex().isValid())
            lista_->setCurrentIndex(suodatin_->index(0, 0));
        paivitaKortti();
        korttiSivu_->setFocus();
    } else {
        esikatselu_->nayta(valittu());
        lista_->setFocus();
        lista_->scrollTo(lista_->currentIndex());
    }
}

void Paaikkuna::paivitaKortti()
{
    kortti_->nayta(valittu());
    QString ryhma = ryhmat_->currentItem() ? ryhmat_->currentItem()->text() : QString();
    ryhma = ryhma.section(u'(', 0, 0).trimmed();
    if (!ryhma.isEmpty() && ryhma.at(0).isDigit())
        ryhma = ryhma.mid(1).trimmed();
    int tarkistettu = 0;
    for (int r = 0; r < suodatin_->rowCount(); ++r)
        if (malli_->havainto(suodatin_->mapToSource(suodatin_->index(r, 0)).row()).tarkistettu())
            ++tarkistettu;
    korttiOtsikko_->setText(QStringLiteral("<b>%1 / %2</b> in %3 · %4 checked")
                                .arg(lista_->currentIndex().row() + 1)
                                .arg(suodatin_->rowCount())
                                .arg(ryhma.toHtmlEscaped())
                                .arg(tarkistettu));
}

void Paaikkuna::muokkaaSaantoja()
{
    const QString p = saantotiedosto();
    if (!QFile::exists(p)) {
        QFile f(p);
        if (f.open(QIODevice::WriteOnly))
            f.write(saantopohja());
    }
    bool ok = QDesktopServices::openUrl(QUrl::fromLocalFile(p));
#ifdef Q_OS_WIN
    if (!ok)
        ok = QProcess::startDetached(QStringLiteral("notepad.exe"), {QDir::toNativeSeparators(p)});
#endif
    statusBar()->showMessage(ok ? QStringLiteral("Add your words and sites, save the file and press F5 to look again.")
                                : QStringLiteral("Could not open %1").arg(QDir::toNativeSeparators(p)),
                             10000);
}

void Paaikkuna::naytaTilasto()
{
    // Ullakon arvauksen mukaan: montako tarkistettu, oikein, väärin.
    struct Rivi {
        int maara = 0, oikein = 0, vaarin = 0;
    };
    QHash<int, Rivi> rivit;
    Rivi yht;
    for (const Havainto &h : malli_->kaikki()) {
        Rivi &r = rivit[int(h.arvaus)];
        ++r.maara;
        ++yht.maara;
        if (h.korjattu) {
            ++r.vaarin;
            ++yht.vaarin;
        } else if (h.vahvistettu) {
            ++r.oikein;
            ++yht.oikein;
        }
    }
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("How well does Ullakko guess?"));
    auto *l = new QVBoxLayout(&d);
    auto *t = new QTableWidget(0, 6, &d);
    t->setHorizontalHeaderLabels({QStringLiteral("Ullakko guessed"), QStringLiteral("Files"), QStringLiteral("Right"),
                                  QStringLiteral("Wrong"), QStringLiteral("Not checked"), QStringLiteral("Right %")});
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    auto lisaa = [t](const QString &nimi, const Rivi &r, bool lihava) {
        const int i = t->rowCount();
        t->insertRow(i);
        const int tarkistettu = r.oikein + r.vaarin;
        const QStringList solut{nimi, QString::number(r.maara), QString::number(r.oikein), QString::number(r.vaarin),
                                QString::number(r.maara - tarkistettu),
                                tarkistettu ? QStringLiteral("%1 %").arg(qRound(100.0 * r.oikein / tarkistettu)) : QStringLiteral("–")};
        for (int c = 0; c < solut.size(); ++c) {
            auto *s = new QTableWidgetItem(solut[c]);
            if (c > 0)
                s->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if (lihava) {
                QFont f = s->font();
                f.setBold(true);
                s->setFont(f);
            }
            t->setItem(i, c, s);
        }
    };
    for (Arvaus a : kaikkiArvaukset())
        if (rivit.contains(int(a)))
            lisaa(arvauksenNimi(a), rivit.value(int(a)), false);
    lisaa(QStringLiteral("All"), yht, true);
    t->resizeColumnsToContents();
    t->horizontalHeader()->setStretchLastSection(true);
    l->addWidget(new QLabel(QStringLiteral("Right = you pressed Enter on the guess, wrong = you corrected it with W.")));
    l->addWidget(t);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    l->addWidget(napit);
    t->setFocus();
    d.resize(620, 480);
    d.exec();
}

void Paaikkuna::paivitaModuulit()
{
    // Hae verkosta (websearch): pois päältä toimintoa ei ole lainkaan (ei valikkoriviä, ei G:tä).
    const bool haku = moduulit::paalla(QStringLiteral("websearch"));
    if (haku && !verkkohaku_) {
        verkkohaku_ = new QAction(QStringLiteral("Search the &web"), this);
        verkkohaku_->setShortcut(QKeySequence(Qt::Key_G));
        connect(verkkohaku_, &QAction::triggered, this, &Paaikkuna::haeVerkosta);
        arvausValikko_->addAction(verkkohaku_);
    } else if (!haku && verkkohaku_) {
        delete verkkohaku_;
        verkkohaku_ = nullptr;
    }
}

void Paaikkuna::haeVerkosta()
{
    const Havainto *h = valittu();
    if (!h)
        return;
    const QString lause = verkkohaku::hakulause(*h);
    if (lause.isEmpty())
        return;
    // Ainoa verkkoon liittyvä toiminto: selain avaa haun. Ullakko ei itse ota yhteyttä eikä lähetä tiedostoa.
    QDesktopServices::openUrl(verkkohaku::osoite(lause));
    statusBar()->showMessage(QStringLiteral("Searching the web for: %1").arg(lause), 6000);
}

void Paaikkuna::valitseModuulit()
{
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("Modules"));
    auto *l = new QListWidget(&d);
    for (const moduulit::Moduuli &m : moduulit::kaikki()) {
        auto *it = new QListWidgetItem(QStringLiteral("%1 — %2").arg(m.nimi, m.kuvaus), l);
        it->setData(Qt::UserRole, m.id);
        it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
        it->setCheckState(moduulit::paalla(m.id) ? Qt::Checked : Qt::Unchecked);
    }
    l->setWordWrap(true);
    l->setCurrentRow(0);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d);
    connect(napit, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    auto *asettelu = new QVBoxLayout(&d);
    asettelu->addWidget(new QLabel(QStringLiteral("Space turns a module on or off · Enter keeps · Esc cancels"), &d));
    asettelu->addWidget(l);
    asettelu->addWidget(napit);
    d.resize(560, 260);
    moduuliValitsin_ = &d;
    l->setFocus();
    const bool ok = d.exec() == QDialog::Accepted;
    moduuliValitsin_ = nullptr;
    if (!ok)
        return;
    for (int i = 0; i < l->count(); ++i)
        moduulit::asetaPaalle(l->item(i)->data(Qt::UserRole).toString(), l->item(i)->checkState() == Qt::Checked);
    paivitaModuulit();
}

void Paaikkuna::naytaTeema(const QString &id)
{
    teemat::kayta(id);
    esikatselu_->paivitaVarit();
    esikatselu_->nayta(valittu());
    if (keski_->currentIndex() != 0)
        paivitaKortti();
    lista_->viewport()->update();
    ryhmat_->viewport()->update();
    paivitaYhteenveto();
}

void Paaikkuna::asetaTeema(const QString &id)
{
    teema_ = teemat::normalisoi(id);
    naytaTeema(teema_);
    QSettings().setValue(QStringLiteral("theme"), teema_);
    statusBar()->showMessage(QStringLiteral("Theme: %1 (Ctrl+T, Ctrl+Shift+T: all themes)").arg(teemat::naytettavaNimi(teema_)), 4000);
}

void Paaikkuna::valitseTeema()
{
    // Sama kuin Kotiruudussa: nuolet esikatselevat heti, Enter pitää, Esc palauttaa entisen.
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("Theme"));
    auto *l = new QListWidget(&d);
    auto lisaa = [l](const QString &id) {
        auto *it = new QListWidgetItem(teemat::naytettavaNimi(id), l);
        it->setData(Qt::UserRole, id);
    };
    lisaa(QStringLiteral("system"));
    for (const teemat::Teema &t : teemat::kaikki())
        lisaa(t.id);
    const QString alkuperainen = teema_;
    for (int i = 0; i < l->count(); ++i)
        if (l->item(i)->data(Qt::UserRole).toString() == alkuperainen)
            l->setCurrentRow(i);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d);
    connect(napit, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    connect(l, &QListWidget::itemActivated, &d, &QDialog::accept);
    auto *asettelu = new QVBoxLayout(&d);
    asettelu->addWidget(new QLabel(QStringLiteral("Arrows preview · Enter keeps · Esc cancels"), &d));
    asettelu->addWidget(l);
    asettelu->addWidget(napit);
    esikatselu__ = true;
    connect(l, &QListWidget::currentItemChanged, &d, [this](QListWidgetItem *it) {
        if (it)
            naytaTeema(it->data(Qt::UserRole).toString());
    });
    teemaValitsin_ = &d;
    l->setFocus();
    const bool ok = d.exec() == QDialog::Accepted && l->currentItem();
    teemaValitsin_ = nullptr;
    esikatselu__ = false;
    if (ok)
        asetaTeema(l->currentItem()->data(Qt::UserRole).toString());
    else
        naytaTeema(alkuperainen);
}

void Paaikkuna::changeEvent(QEvent *e)
{
    QMainWindow::changeEvent(e);
    // System-teema: Windowsin vaalea/tumma tila vaihtui kesken käytön.
    if (e->type() == QEvent::ThemeChange && teema_ == QLatin1String("system") && !esikatselu__)
        QTimer::singleShot(0, this, [this] { naytaTeema(QStringLiteral("system")); });
}

void Paaikkuna::naytaPaletti()
{
    QList<QAction *> kaikki;
    for (QAction *valikko : menuBar()->actions())
        if (valikko->menu())
            for (QAction *a : valikko->menu()->actions())
                if (!a->isSeparator())
                    kaikki.append(a);
    Komentopaletti p(kaikki, this);
    p.exec();
}

void Paaikkuna::naytaNappaimet()
{
    QStringList rivit;
    auto rivi = [&](const QString &nappi, const QString &mita) {
        rivit.append(QStringLiteral("<tr><td style='padding-right:18px'><b>%1</b></td><td>%2</td></tr>")
                         .arg(nappi.toHtmlEscaped(), mita.toHtmlEscaped()));
    };
    rivi(QStringLiteral("↑ ↓  PgUp PgDn  Home End"), QStringLiteral("Move in the list"));
    rivi(QStringLiteral("Type letters"), QStringLiteral("Jump to a file name"));
    rivi(QStringLiteral("Tab / Shift+Tab"), QStringLiteral("Groups → list → details"));
    rivi(QStringLiteral("1–9 (in groups)"), QStringLiteral("Choose a group"));
    for (QAction *valikko : menuBar()->actions())
        if (valikko->menu())
            for (QAction *a : valikko->menu()->actions())
                if (!a->isSeparator() && !a->shortcuts().isEmpty()) {
                    QStringList n;
                    for (const QKeySequence &k : a->shortcuts())
                        n.append(k.toString(QKeySequence::NativeText));
                    rivi(n.join(QStringLiteral(", ")), a->text().remove(u'&').remove(QStringLiteral("…")));
                }
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("Keyboard shortcuts"));
    auto *l = new QVBoxLayout(&d);
    auto *t = new QLabel(QStringLiteral("<table>%1</table>").arg(rivit.join(QString())));
    l->addWidget(t);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    l->addWidget(napit);
    d.exec();
}

bool Paaikkuna::eventFilter(QObject *o, QEvent *e)
{
    if (e->type() != QEvent::KeyPress)
        return QMainWindow::eventFilter(o, e);
    auto *k = static_cast<QKeyEvent *>(e);
    const bool enter = (k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter)
                       && (k->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier;
    if (o == lista_ && enter) {
        merkitseOikein();
        return true;
    }
    if (o == korttiSivu_) {
        switch (k->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (enter) {
                merkitseOikein();
                return true;
            }
            break;
        case Qt::Key_Right:
        case Qt::Key_Down:
            siirry(1);
            return true;
        case Qt::Key_Left:
        case Qt::Key_Up:
            siirry(-1);
            return true;
        case Qt::Key_PageDown:
        case Qt::Key_PageUp:
        case Qt::Key_Home:
        case Qt::Key_End: {
            QScrollBar *v = kortti_->verticalScrollBar();
            const int askel = v->pageStep();
            v->setValue(k->key() == Qt::Key_PageDown ? v->value() + askel
                        : k->key() == Qt::Key_PageUp ? v->value() - askel
                        : k->key() == Qt::Key_Home   ? v->minimum()
                                                     : v->maximum());
            return true;
        }
        case Qt::Key_Escape:
            vaihdaKorttitila();
            return true;
        default:
            break;
        }
    }
    if (o == ryhmat_ && k->modifiers() == Qt::NoModifier && k->key() >= Qt::Key_1 && k->key() <= Qt::Key_9) {
        const int r = k->key() - Qt::Key_1;
        if (r < ryhmat_->count())
            ryhmat_->setCurrentRow(r);
        return true;
    }
    if (o == ryhmat_ && (k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter)) {
        lista_->setFocus();   // Enter ryhmässä: listaan
        return true;
    }
    if (o == haku_) {
        if (k->key() == Qt::Key_Escape) {
            haku_->clear();
            haku_->hide();
            lista_->setFocus();
            return true;
        }
        if (k->key() == Qt::Key_Down || k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter) {
            lista_->setFocus();
            if (!lista_->currentIndex().isValid())
                lista_->setCurrentIndex(suodatin_->index(0, 0));
            return true;
        }
    }
    return QMainWindow::eventFilter(o, e);
}

void Paaikkuna::closeEvent(QCloseEvent *e)
{
    QSettings s;
    s.setValue(QStringLiteral("window"), saveGeometry());
    s.setValue(QStringLiteral("splitter"), jako_->saveState());
    QMainWindow::closeEvent(e);
}
