#include "paaikkuna.h"
#include "esikatselu.h"
#include "malli.h"
#include "paletti.h"
#include "rivi.h"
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
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent>

namespace {
QString korjausloki()
{
    const QString kansio = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(kansio);
    return kansio + QStringLiteral("/corrections.jsonl");
}
} // namespace

Paaikkuna::Paaikkuna(QWidget *parent) : QMainWindow(parent)
{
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
    auto *keski = new QWidget;
    auto *kl = new QVBoxLayout(keski);
    kl->setContentsMargins(0, 0, 0, 0);
    kl->setSpacing(0);
    kl->addWidget(haku_);
    kl->addWidget(lista_);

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
    arvaus->addAction(QStringLiteral("&Wrong guess…"), QKeySequence(Qt::Key_W), this, &Paaikkuna::vaaraArvaus);
    arvaus->addAction(QStringLiteral("&Filter"), QKeySequence::Find, this, &Paaikkuna::naytaSuodatus);

    QMenu *nakyma = menuBar()->addMenu(QStringLiteral("&View"));
    QAction *paneeli = nakyma->addAction(QStringLiteral("&Details panel"));
    paneeli->setShortcut(QKeySequence(Qt::Key_Space));
    paneeli->setCheckable(true);
    paneeli->setChecked(true);
    connect(paneeli, &QAction::toggled, esikatselu_, &QWidget::setVisible);
    nakyma->addAction(QStringLiteral("&Command palette…"), QKeySequence(QStringLiteral("Ctrl+K")), this, &Paaikkuna::naytaPaletti);

    QMenu *ohje = menuBar()->addMenu(QStringLiteral("&Help"));
    QAction *nappaimet = ohje->addAction(QStringLiteral("&Keyboard shortcuts"), this, &Paaikkuna::naytaNappaimet);
    nappaimet->setShortcuts({QKeySequence(Qt::Key_F1), QKeySequence(QStringLiteral("?"))});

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
    const Konteksti k = rakennaKonteksti(sisalto);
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
    yhteenveto_->setText(QStringLiteral("<b>%1 items · %2</b> — %3")
                             .arg(kaikki.size())
                             .arg(QLocale(QLocale::English).formattedDataSize(koko, 1, QLocale::DataSizeTraditionalFormat),
                                  osat.join(QStringLiteral(" · ")).toHtmlEscaped()));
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
    kirjaaKorjaus(*h, oikea);
    malli_->korjaa(rivi, oikea);
    if (seuraavaLahde.isValid())
        lista_->setCurrentIndex(suodatin_->mapFromSource(seuraavaLahde));
    statusBar()->showMessage(QStringLiteral("Saved: %1 is %2. Thanks, this helps improve the guesses.")
                                 .arg(h->nimi, arvauksenNimi(oikea).toLower()),
                             6000);
}

void Paaikkuna::kirjaaKorjaus(const Havainto &h, Arvaus oikea)
{
    // Väärät arvaukset talteen hiontaa varten (docs/tunnistus.md, Hiontavaihe). Vain paikallisesti.
    korjaukset_.insert(h.polku, oikea);
    QFile f(korjausloki());
    if (!f.open(QIODevice::Append | QIODevice::Text))
        return;
    QJsonObject o{
        {QStringLiteral("time"), QDateTime::currentDateTime().toString(Qt::ISODate)},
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
        if (o.contains(QStringLiteral("path")))
            korjaukset_.insert(o.value(QStringLiteral("path")).toString(), Arvaus(o.value(QStringLiteral("correctId")).toInt()));
    }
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
