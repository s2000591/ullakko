#include "tunnistus.h"

#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMimeDatabase>
#include <QPdfDocument>
#include <QPdfSelection>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>

#include <algorithm>

#include <private/qzipreader_p.h>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#include <msi.h>
#include <msiquery.h>
#endif

namespace {
using RE = QRegularExpression;
constexpr auto I = RE::CaseInsensitiveOption | RE::UseUnicodePropertiesOption;

QString paateOf(const QString &nimi)
{
    return QFileInfo(nimi).suffix().toLower();
}

const QSet<QString> &pakatut()
{
    static const QSet<QString> s{QStringLiteral("zip"), QStringLiteral("7z"),  QStringLiteral("rar"),
                                 QStringLiteral("tar"), QStringLiteral("gz"),  QStringLiteral("tgz"),
                                 QStringLiteral("xz"),  QStringLiteral("bz2"), QStringLiteral("zst")};
    return s;
}

const QSet<QString> &toimistot()
{
    static const QSet<QString> s{QStringLiteral("doc"), QStringLiteral("docx"), QStringLiteral("xls"),
                                 QStringLiteral("xlsx"), QStringLiteral("ppt"), QStringLiteral("pptx"),
                                 QStringLiteral("odt"), QStringLiteral("ods"), QStringLiteral("odp"),
                                 QStringLiteral("rtf"), QStringLiteral("epub")};
    return s;
}

const QSet<QString> &keskeneraiset()
{
    static const QSet<QString> s{QStringLiteral("crdownload"), QStringLiteral("part"), QStringLiteral("partial"),
                                 QStringLiteral("download"), QStringLiteral("opdownload"), QStringLiteral("tmp")};
    return s;
}

// Yleisiä näytön kokoja (kuvakaappauksen tunnistus).
bool naytonKoko(QSize s)
{
    static const QList<QSize> koot{{1920, 1080}, {2560, 1440}, {3840, 2160}, {1366, 768}, {1536, 864},
                                   {1440, 900},  {1680, 1050}, {2560, 1600}, {2880, 1800}, {1600, 900},
                                   {1280, 800},  {1920, 1200}, {3440, 1440}, {2256, 1504}, {2736, 1824}};
    return koot.contains(s) || koot.contains(s.transposed());
}

QString kuvaaKoko(qint64 tavua)
{
    return QLocale(QLocale::English).formattedDataSize(tavua, 1, QLocale::DataSizeTraditionalFormat);
}

#ifdef Q_OS_WIN
std::wstring leveaPolku(const QString &p)
{
    return QDir::toNativeSeparators(p).toStdWString();
}

QString lueZoneIdentifier(const QString &polku)
{
    const std::wstring nimi = leveaPolku(polku) + L":Zone.Identifier";
    HANDLE h = CreateFileW(nimi.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    char puskuri[8192];
    DWORD luettu = 0;
    const BOOL ok = ReadFile(h, puskuri, sizeof(puskuri) - 1, &luettu, nullptr);
    CloseHandle(h);
    if (!ok)
        return {};
    return QString::fromUtf8(puskuri, int(luettu));
}

bool onPilvessa(const QString &polku)
{
    const DWORD a = GetFileAttributesW(leveaPolku(polku).c_str());
    if (a == INVALID_FILE_ATTRIBUTES)
        return false;
    return a & (FILE_ATTRIBUTE_OFFLINE | 0x00040000 /*RECALL_ON_OPEN*/ | 0x00400000 /*RECALL_ON_DATA_ACCESS*/);
}

// Exen versiotiedot: tuotteen nimi, valmistaja, versio.
struct Versiotiedot {
    QString tuote, valmistaja, kuvaus, versio;
};
Versiotiedot lueVersiotiedot(const QString &polku)
{
    Versiotiedot v;
    const std::wstring p = leveaPolku(polku);
    DWORD kahva = 0;
    const DWORD koko = GetFileVersionInfoSizeW(p.c_str(), &kahva);
    if (!koko)
        return v;
    QByteArray data(int(koko), 0);
    if (!GetFileVersionInfoW(p.c_str(), 0, koko, data.data()))
        return v;
    struct Kieli {
        WORD kieli, koodisivu;
    } *kielet = nullptr;
    UINT pituus = 0;
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void **>(&kielet), &pituus)
        || pituus < sizeof(Kieli))
        return v;
    auto arvo = [&](const wchar_t *nimi) {
        wchar_t avain[128];
        swprintf(avain, 128, L"\\StringFileInfo\\%04x%04x\\%ls", kielet[0].kieli, kielet[0].koodisivu, nimi);
        wchar_t *teksti = nullptr;
        UINT n = 0;
        if (VerQueryValueW(data.data(), avain, reinterpret_cast<void **>(&teksti), &n) && n > 0)
            return QString::fromWCharArray(teksti).trimmed();
        return QString();
    };
    v.tuote = arvo(L"ProductName");
    v.valmistaja = arvo(L"CompanyName");
    v.kuvaus = arvo(L"FileDescription");
    v.versio = arvo(L"ProductVersion");
    return v;
}

// Exen digitaalisen allekirjoituksen tekijä (ei tarkista luotettavuutta, vain lukee nimen).
QString allekirjoittaja(const QString &polku)
{
    const std::wstring p = leveaPolku(polku);
    HCERTSTORE kauppa = nullptr;
    HCRYPTMSG viesti = nullptr;
    DWORD koodaus = 0, sisalto = 0, muoto = 0;
    if (!CryptQueryObject(CERT_QUERY_OBJECT_FILE, p.c_str(), CERT_QUERY_CONTENT_FLAG_PKCS7_SIGNED_EMBED,
                          CERT_QUERY_FORMAT_FLAG_BINARY, 0, &koodaus, &sisalto, &muoto, &kauppa, &viesti, nullptr))
        return {};
    QString nimi;
    DWORD koko = 0;
    if (CryptMsgGetParam(viesti, CMSG_SIGNER_INFO_PARAM, 0, nullptr, &koko) && koko > 0) {
        QByteArray puskuri(int(koko), 0);
        if (CryptMsgGetParam(viesti, CMSG_SIGNER_INFO_PARAM, 0, puskuri.data(), &koko)) {
            const auto *tieto = reinterpret_cast<PCMSG_SIGNER_INFO>(puskuri.data());
            CERT_INFO haku{};
            haku.Issuer = tieto->Issuer;
            haku.SerialNumber = tieto->SerialNumber;
            PCCERT_CONTEXT varmenne = CertFindCertificateInStore(kauppa, X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, 0,
                                                                 CERT_FIND_SUBJECT_CERT, &haku, nullptr);
            if (varmenne) {
                wchar_t n[512];
                if (CertGetNameStringW(varmenne, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, nullptr, n, 512) > 1)
                    nimi = QString::fromWCharArray(n);
                CertFreeCertificateContext(varmenne);
            }
        }
    }
    if (kauppa)
        CertCloseStore(kauppa, 0);
    if (viesti)
        CryptMsgClose(viesti);
    return nimi.trimmed();
}

// MSI-paketin yhteenvetotiedot: aihe (yleensä tuotteen nimi) ja tekijä (valmistaja).
std::pair<QString, QString> msinTiedot(const QString &polku)
{
    MSIHANDLE h = 0;
    if (MsiGetSummaryInformationW(0, leveaPolku(polku).c_str(), 0, &h) != ERROR_SUCCESS)
        return {};
    auto arvo = [h](UINT id) {
        UINT tyyppi = 0;
        INT luku = 0;
        FILETIME aika{};
        wchar_t teksti[512];
        DWORD pituus = 512;
        if (MsiSummaryInfoGetPropertyW(h, id, &tyyppi, &luku, &aika, teksti, &pituus) == ERROR_SUCCESS && tyyppi == 30 /*VT_LPSTR*/)
            return QString::fromWCharArray(teksti, int(pituus)).trimmed();
        return QString();
    };
    const auto tulos = std::pair<QString, QString>(arvo(3 /*PID_SUBJECT*/), arvo(4 /*PID_AUTHOR*/));
    MsiCloseHandle(h);
    return tulos;
}
#endif

void lisaa(Havainto &h, Arvaus a, int pisteet, const QString &perustelu)
{
    h.vihjeet.append({a, pisteet, perustelu});
}

QString lainaa(const QStringList &sanat)
{
    QStringList l;
    for (const QString &s : sanat.mid(0, 3))
        l.append(u'\'' + s + u'\'');
    return l.join(QStringLiteral(", "));
}
} // namespace

// --- Säännöt -----------------------------------------------------------------------------------

QString saantotunnus(Arvaus a)
{
    switch (a) {
    case Arvaus::Official: return QStringLiteral("Official");
    default: return arvauksenNimi(a);
    }
}

const Saannot &oletusSaannot()
{
    static const Saannot s{
        {
            {Arvaus::Receipt,
             {QStringLiteral("kuitti"), QStringLiteral("receipt"), QStringLiteral("order confirmation"),
              QStringLiteral("tilausvahvistus"), QStringLiteral("maksettu"), QStringLiteral("paid"),
              QStringLiteral("payment received"), QStringLiteral("kiitos tilauksestasi"),
              QStringLiteral("thank you for your order"), QStringLiteral("order number"), QStringLiteral("tilausnumero"),
              QStringLiteral("toimitusosoite"), QStringLiteral("shipping address")}},
            {Arvaus::Invoice,
             {QStringLiteral("lasku"), QStringLiteral("invoice"), QStringLiteral("eräpäivä"), QStringLiteral("due date"),
              QStringLiteral("viitenumero"), QStringLiteral("reference number"), QStringLiteral("iban"),
              QStringLiteral("bic"), QStringLiteral("maksettava"), QStringLiteral("amount due"),
              QStringLiteral("laskun numero"), QStringLiteral("invoice number")}},
            {Arvaus::Manual,
             {QStringLiteral("käyttöohje"), QStringLiteral("user manual"), QStringLiteral("owner's manual"),
              QStringLiteral("user guide"), QStringLiteral("safety instructions"), QStringLiteral("turvallisuusohjeet"),
              QStringLiteral("specifications"), QStringLiteral("tekniset tiedot"), QStringLiteral("warranty"),
              QStringLiteral("takuu"), QStringLiteral("getting started"), QStringLiteral("troubleshooting")}},
            {Arvaus::Article,
             {QStringLiteral("abstract"), QStringLiteral("tiivistelmä"), QStringLiteral("doi:"), QStringLiteral("arxiv"),
              QStringLiteral("references"), QStringLiteral("introduction"), QStringLiteral("keywords"),
              QStringLiteral("et al.")}},
            {Arvaus::Official,
             {QStringLiteral("sopimus"), QStringLiteral("agreement"), QStringLiteral("päätös"), QStringLiteral("decision"),
              QStringLiteral("sopimusehdot"), QStringLiteral("terms and conditions"), QStringLiteral("hakemus"),
              QStringLiteral("kansaneläkelaitos"), QStringLiteral("verohallinto"), QStringLiteral("muutoksenhaku"),
              QStringLiteral("allekirjoitus"), QStringLiteral("signature")}},
        },
        {
            {QStringLiteral("shop"),
             {QStringLiteral("thomann."), QStringLiteral("verkkokauppa.com"), QStringLiteral("gigantti."),
              QStringLiteral("power.fi"), QStringLiteral("jimms."), QStringLiteral("amazon."), QStringLiteral("zalando."),
              QStringLiteral("ebay."), QStringLiteral("clasohlson."), QStringLiteral("biltema."), QStringLiteral("motonet."),
              QStringLiteral("ikea."), QStringLiteral("k-ruoka."), QStringLiteral("s-kaupat."), QStringLiteral("tokmanni."),
              QStringLiteral("aliexpress."), QStringLiteral("musiikki-kauppa"), QStringLiteral("soundium."),
              QStringLiteral("bauhaus."), QStringLiteral("puuilo."), QStringLiteral("prisma."), QStringLiteral("paypal.")}},
            {QStringLiteral("bank or authority"),
             {QStringLiteral("op.fi"), QStringLiteral("nordea."), QStringLiteral("danskebank."), QStringLiteral("s-pankki."),
              QStringLiteral("kela.fi"), QStringLiteral("vero.fi"), QStringLiteral("omakanta.fi"), QStringLiteral("suomi.fi"),
              QStringLiteral("traficom.fi"), QStringLiteral("turku.fi"), QStringLiteral("te-palvelut.fi"),
              QStringLiteral("tyomarkkinatori.fi"), QStringLiteral("kanta.fi")}},
            {QStringLiteral("music software or samples"),
             {QStringLiteral("kvraudio."), QStringLiteral("pluginboutique."), QStringLiteral("native-instruments."),
              QStringLiteral("u-he.com"), QStringLiteral("arturia."), QStringLiteral("splice."), QStringLiteral("loopmasters."),
              QStringLiteral("musicradar."), QStringLiteral("bandcamp."), QStringLiteral("renoise."), QStringLiteral("itch.io"),
              QStringLiteral("vital.audio"), QStringLiteral("focusrite."), QStringLiteral("steinberg.")}},
            {QStringLiteral("software"),
             {QStringLiteral("github.com"), QStringLiteral("githubusercontent.com"), QStringLiteral("sourceforge."),
              QStringLiteral("microsoft.com"), QStringLiteral("python.org"), QStringLiteral("qt.io")}},
            {QStringLiteral("science"),
             {QStringLiteral("arxiv.org"), QStringLiteral("doi.org"), QStringLiteral("sciencedirect."),
              QStringLiteral("springer."), QStringLiteral("nature.com"), QStringLiteral("researchgate."),
              QStringLiteral("ncbi.nlm.nih.gov"), QStringLiteral("jstor.")}},
            {QStringLiteral("manuals"),
             {QStringLiteral("manualslib."), QStringLiteral("manua.ls"), QStringLiteral("manualzz.")}},
        },
    };
    return s;
}

bool lataaSaannot(const QString &polku, Saannot &s, QString *virhe)
{
    QFile f(polku);
    if (!f.open(QIODevice::ReadOnly))
        return true;   // ei tiedostoa = ei omia sääntöjä
    QJsonParseError e;
    const QJsonDocument d = QJsonDocument::fromJson(f.readAll(), &e);
    if (e.error != QJsonParseError::NoError || !d.isObject()) {
        if (virhe)
            *virhe = QStringLiteral("rules.json: %1 (at character %2)").arg(e.errorString()).arg(e.offset);
        return false;
    }
    Saannot uusi = s;
    const QJsonObject sanat = d.object().value(QStringLiteral("words")).toObject();
    for (auto it = sanat.begin(); it != sanat.end(); ++it) {
        bool loytyi = false;
        for (auto &[a, lista] : uusi.sanat)
            if (saantotunnus(a).compare(it.key(), Qt::CaseInsensitive) == 0) {
                for (const QJsonValue &v : it.value().toArray())
                    lista.append(v.toString());
                loytyi = true;
            }
        if (!loytyi) {
            if (virhe)
                *virhe = QStringLiteral("rules.json: unknown word group \"%1\" (use Receipt, Invoice, Manual, Article or Official)").arg(it.key());
            return false;
        }
    }
    const QJsonObject sivustot = d.object().value(QStringLiteral("sites")).toObject();
    for (auto it = sivustot.begin(); it != sivustot.end(); ++it) {
        QStringList lisatyt;
        for (const QJsonValue &v : it.value().toArray())
            lisatyt.append(v.toString().toLower());
        bool loytyi = false;
        for (auto &[ryhma, lista] : uusi.sivustot)
            if (ryhma.compare(it.key(), Qt::CaseInsensitive) == 0) {
                // Käyttäjän sivustot ensin, jotta ne voittavat sisäänrakennetut.
                lista = lisatyt + lista;
                loytyi = true;
            }
        if (!loytyi)
            uusi.sivustot.prepend({it.key().toLower(), lisatyt});   // uusi oma ryhmä
    }
    s = uusi;
    return true;
}

QByteArray saantopohja()
{
    return QByteArrayLiteral(R"({
  "_help": "Your own words and sites for Ullakko. Words are searched in PDF and Word text. Sites are parts of the download address (e.g. 'gigantti.'). Groups for words: Receipt, Invoice, Manual, Article, Official. Groups for sites: shop, bank or authority, music software or samples, software, science, manuals (or a new name). Save and press F5 in Ullakko.",
  "words": {
    "Receipt": [],
    "Invoice": [],
    "Manual": [],
    "Article": [],
    "Official": []
  },
  "sites": {
    "shop": [],
    "bank or authority": [],
    "music software or samples": []
  }
}
)");
}

// --- Apufunktiot ---------------------------------------------------------------------------------

Latausosoite puraZoneIdentifier(const QString &sisalto)
{
    Latausosoite l;
    for (const QString &rivi : sisalto.split(u'\n')) {
        const QString r = rivi.trimmed();
        if (r.startsWith(QLatin1String("HostUrl="), Qt::CaseInsensitive))
            l.osoite = r.mid(8);
        else if (r.startsWith(QLatin1String("ReferrerUrl="), Qt::CaseInsensitive))
            l.sivu = r.mid(12);
    }
    // about:internet = selain ei kertonut osoitetta.
    const QUrl u(l.osoite.isEmpty() || l.osoite.startsWith(QLatin1String("about:")) ? l.sivu : l.osoite);
    l.palvelin = u.host().toLower();
    return l;
}

QString normalisoi(const QString &s)
{
    QString n;
    for (const QChar c : s.toLower())
        if (c.isLetterOrNumber())
            n.append(c);
    return n;
}

QString lahteenRyhma(const QString &palvelin, const Saannot &s)
{
    for (const auto &[ryhma, palvelimet] : s.sivustot)
        for (const QString &p : palvelimet)
            if (!p.isEmpty() && palvelin.contains(p.toLower()))
                return ryhma;
    return {};
}

QList<Vihje> lahteenVihjeet(const QString &palvelin, const QString &paate, const Saannot &s)
{
    QList<Vihje> v;
    const QString ryhma = lahteenRyhma(palvelin, s);
    const bool pdf = paate == u"pdf" || paate == u"docx" || paate == u"odt";
    const QString mista = QStringLiteral("Downloaded from %1 (%2)").arg(palvelin, ryhma);
    if (ryhma == u"shop" && pdf)
        v.append({Arvaus::Receipt, 30, mista});
    else if (ryhma == u"bank or authority" && pdf) {
        v.append({Arvaus::Official, 25, mista});
        v.append({Arvaus::Invoice, 15, mista});
    } else if (ryhma == u"science" && pdf)
        v.append({Arvaus::Article, 35, mista});
    else if (ryhma == u"manuals" && pdf)
        v.append({Arvaus::Manual, 45, mista});
    else if ((ryhma == u"software" || ryhma == u"music software or samples") && (paate == u"exe" || paate == u"msi"))
        v.append({Arvaus::Installer, 15, mista});
    return v;
}

QList<Vihje> nimenVihjeet(const QString &nimi)
{
    QList<Vihje> v;
    const QString paate = paateOf(nimi);
    const QString runko = QFileInfo(nimi).completeBaseName();

    if (keskeneraiset().contains(paate))
        v.append({Arvaus::Unfinished, 70, QStringLiteral("Ends in .%1: the browser has not finished downloading it").arg(paate)});

    static const RE kuvakaappaus(QStringLiteral(R"(^(screenshot|screen shot|näyttökuva|kuvakaappaus|snip|capture)\b|^Screenshot_)"), I);
    if (kuvakaappaus.match(nimi).hasMatch())
        v.append({Arvaus::Screenshot, 40, QStringLiteral("Name looks like a screenshot")});
    static const RE kamera(QStringLiteral(R"(^(IMG|PXL|DSC|DSCN|DSCF|DJI|GOPR)[_\-]?\d)"), I);
    if (kamera.match(nimi).hasMatch())
        v.append({Arvaus::Image, 30, QStringLiteral("Camera-style file name")});

    if (paate == u"msi")
        v.append({Arvaus::Installer, 50, QStringLiteral("Windows installer package (.msi)")});
    if (paate == u"exe") {
        static const RE asennus(QStringLiteral(R"(setup|install|installer|[_\-.]x64|[_\-.]x86|amd64|arm64|win64|win32|[_\-.]win\b|[_\-.]windows)"), I);
        static const RE versio(QStringLiteral(R"(\d+\.\d+(\.\d+)?)"));
        if (asennus.match(runko).hasMatch())
            v.append({Arvaus::Installer, 40, QStringLiteral("Name says it is an installer")});
        else
            v.append({Arvaus::Installer, 25, QStringLiteral("Program file (.exe) in a download folder")});
        if (versio.match(runko).hasMatch())
            v.append({Arvaus::Installer, 10, QStringLiteral("Name has a version number")});
    }
    if (paate == u"iso" || paate == u"img" || paate == u"dmg")
        v.append({Arvaus::Installer, 25, QStringLiteral("Disk image (.%1)").arg(paate)});

    static const RE kopio(QStringLiteral(R"(( \(\d+\)| - (copy|kopio)( \(\d+\))?)$)"), I);
    if (kopio.match(runko).hasMatch())
        v.append({Arvaus::Copy, 30, QStringLiteral("Name ends like a copy (\"%1\")").arg(kopio.match(runko).captured(1).trimmed())});

    struct Sana {
        RE re;
        Arvaus a;
        const char *perustelu;
    };
    static const QList<Sana> sanat{
        {RE(QStringLiteral(R"(invoice|lasku|faktura|rechnung)"), I), Arvaus::Invoice, "Name mentions an invoice"},
        {RE(QStringLiteral(R"(receipt|kuitti|kvitto|order|tilaus|ostos)"), I), Arvaus::Receipt, "Name mentions a receipt or order"},
        {RE(QStringLiteral(R"(manual|ohje|guide|handbook|datasheet|handbuch|instructions)"), I), Arvaus::Manual, "Name mentions a manual"},
        {RE(QStringLiteral(R"(contract|agreement|sopimus|päätös|paatos|decision|hakemus)"), I), Arvaus::Official, "Name mentions a contract or decision"},
        {RE(QStringLiteral(R"(^\d{4}\.\d{4,5}(v\d+)?$|arxiv)"), I), Arvaus::Article, "Name looks like an arXiv paper"},
    };
    if (paate == u"pdf")
        for (const Sana &s : sanat)
            if (s.re.match(runko).hasMatch())
                v.append({s.a, 25, QString::fromUtf8(s.perustelu)});
    return v;
}

QList<Vihje> tekstinVihjeet(const QString &teksti, const Saannot &s)
{
    const QString t = teksti.toLower();
    QList<Vihje> v;
    for (const auto &[arvaus, sanat] : s.sanat) {
        QStringList osumat;
        for (const QString &sana : sanat) {
            if (sana.trimmed().isEmpty())
                continue;
            // Sanan raja: "paid" ei saa osua sanaan "unpaid" eikä "bic" sanaan "public".
            const RE re(QStringLiteral("(?<![\\p{L}])") + RE::escape(sana.trimmed().toLower()) + QStringLiteral("(?![\\p{L}])"), I);
            if (re.match(t).hasMatch())
                osumat.append(sana.trimmed());
        }
        if (!osumat.isEmpty())
            v.append({arvaus, qMin(48, 12 * int(osumat.size())), QStringLiteral("Text contains %1").arg(lainaa(osumat))});
    }
    return v;
}

QStringList zipinSisalto(const QString &polku, int enintaan)
{
    // Keskushakemisto luetaan lopusta: ei purkamista, ei koko tiedoston lukemista.
    QFile f(polku);
    if (!f.open(QIODevice::ReadOnly) || f.size() < 22)
        return {};
    const qint64 hanta = qMin<qint64>(f.size(), 66000);
    f.seek(f.size() - hanta);
    const QByteArray loppu = f.read(hanta);
    const int eocd = loppu.lastIndexOf(QByteArray("PK\x05\x06", 4));
    if (eocd < 0 || eocd + 22 > loppu.size())
        return {};
    auto u16 = [](const char *p) { return quint16(quint8(p[0]) | quint8(p[1]) << 8); };
    auto u32 = [](const char *p) {
        return quint32(quint8(p[0]) | quint8(p[1]) << 8 | quint8(p[2]) << 16 | quint32(quint8(p[3])) << 24);
    };
    const char *e = loppu.constData() + eocd;
    const quint16 maara = u16(e + 10);
    const quint32 koko = u32(e + 12);
    const quint32 alku = u32(e + 16);
    if (alku == 0xffffffffu || koko > 64u * 1024 * 1024)
        return {};   // ZIP64 tai epäilyttävä: ei lueta
    f.seek(alku);
    const QByteArray hak = f.read(koko);
    QStringList nimet;
    int i = 0;
    for (int n = 0; n < maara && i + 46 <= hak.size() && nimet.size() < enintaan; ++n) {
        const char *p = hak.constData() + i;
        if (u32(p) != 0x02014b50u)
            break;
        const quint16 liput = u16(p + 8);
        const int nimenPituus = u16(p + 28), lisa = u16(p + 30), kommentti = u16(p + 32);
        if (i + 46 + nimenPituus > hak.size())
            break;
        const QByteArray nimi = hak.mid(i + 46, nimenPituus);
        nimet.append((liput & 0x800) ? QString::fromUtf8(nimi) : QString::fromLatin1(nimi));
        i += 46 + nimenPituus + lisa + kommentti;
    }
    return nimet;
}

QString sisallonKuvaus(const QStringList &nimet)
{
    struct Laji {
        QStringList paatteet;
        const char *yksi;
        const char *monta;
    };
    static const QList<Laji> lajit{
        {{QStringLiteral("vst3"), QStringLiteral("clap"), QStringLiteral("component"), QStringLiteral("dll")}, "plugin", "plugins"},
        {{QStringLiteral("wav"), QStringLiteral("aif"), QStringLiteral("aiff"), QStringLiteral("flac"), QStringLiteral("mp3"), QStringLiteral("ogg")}, "audio file", "audio files"},
        {{QStringLiteral("ttf"), QStringLiteral("otf"), QStringLiteral("woff"), QStringLiteral("woff2")}, "font", "fonts"},
        {{QStringLiteral("exe"), QStringLiteral("msi")}, "program", "programs"},
        {{QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("png"), QStringLiteral("gif"), QStringLiteral("webp")}, "image", "images"},
        {{QStringLiteral("pdf")}, "PDF", "PDFs"},
        {{QStringLiteral("mid"), QStringLiteral("midi")}, "MIDI file", "MIDI files"},
        {{QStringLiteral("fxp"), QStringLiteral("fxb"), QStringLiteral("vstpreset"), QStringLiteral("h2p"), QStringLiteral("nmsv")}, "preset", "presets"},
        {{QStringLiteral("py"), QStringLiteral("cpp"), QStringLiteral("h"), QStringLiteral("js"), QStringLiteral("lua")}, "source file", "source files"},
    };
    QList<int> maarat(lajit.size(), 0);
    int tiedostoja = 0;
    // Pluginit ovat usein kansioita (Surge XT.vst3/...): lasketaan kukin paketti kerran.
    static const QStringList paketit{QStringLiteral(".vst3/"), QStringLiteral(".component/"), QStringLiteral(".clap/"),
                                     QStringLiteral(".vst/"), QStringLiteral(".app/")};
    QSet<QString> nahdytPaketit;
    for (const QString &n : nimet) {
        const QString pienet = n.toLower();
        bool paketissa = false;
        for (const QString &pk : paketit) {
            const int i = pienet.indexOf(pk);
            if (i >= 0) {
                paketissa = true;
                const QString paketti = pienet.left(i + pk.size());
                if (!nahdytPaketit.contains(paketti) && pk != u".app/") {
                    nahdytPaketit.insert(paketti);
                    ++maarat[0];
                    ++tiedostoja;
                }
                break;
            }
        }
        if (paketissa || n.endsWith(u'/'))
            continue;   // paketin sisältö tai kansio
        ++tiedostoja;
        const QString p = QFileInfo(n).suffix().toLower();
        for (int i = 0; i < lajit.size(); ++i)
            if (lajit[i].paatteet.contains(p))
                ++maarat[i];
    }
    if (tiedostoja == 0)
        return {};
    QList<int> jarjestys;
    for (int i = 0; i < lajit.size(); ++i)
        if (maarat[i] > 0)
            jarjestys.append(i);
    std::sort(jarjestys.begin(), jarjestys.end(), [&](int a, int b) { return maarat[a] > maarat[b]; });
    QStringList osat;
    for (int i : jarjestys.mid(0, 3))
        osat.append(QStringLiteral("%1 %2").arg(maarat[i]).arg(QString::fromUtf8(maarat[i] == 1 ? lajit[i].yksi : lajit[i].monta)));
    if (osat.isEmpty())
        return QStringLiteral("Contains %1 files").arg(tiedostoja);
    return QStringLiteral("Contains %1 (%2 items in total)").arg(osat.join(QStringLiteral(", "))).arg(tiedostoja);
}

const AsennettuOhjelma *loydaAsennettu(const QString &tuote, const QString &tiedostonimi,
                                       const QList<AsennettuOhjelma> &asennetut)
{
    QStringList ehdokkaat;
    if (!tuote.isEmpty())
        ehdokkaat.append(normalisoi(tuote));
    // Tiedostonimestä: sanat ennen ensimmäistä numeroa sisältävää osaa, ilman asennussanoja.
    static const RE erotin(QStringLiteral(R"([\s_\-.]+)"));
    static const QSet<QString> ohita{QStringLiteral("setup"), QStringLiteral("install"), QStringLiteral("installer"),
                                     QStringLiteral("win"), QStringLiteral("windows"), QStringLiteral("x64"),
                                     QStringLiteral("x86"), QStringLiteral("win64"), QStringLiteral("win32"),
                                     QStringLiteral("full"), QStringLiteral("latest")};
    QString nimesta;
    for (const QString &osa : QFileInfo(tiedostonimi).completeBaseName().split(erotin, Qt::SkipEmptyParts)) {
        if (std::any_of(osa.begin(), osa.end(), [](QChar c) { return c.isDigit(); }))
            break;
        if (!ohita.contains(osa.toLower()))
            nimesta += osa;
    }
    if (!nimesta.isEmpty())
        ehdokkaat.append(normalisoi(nimesta));

    for (const QString &e : ehdokkaat) {
        if (e.size() < 4)
            continue;
        for (const AsennettuOhjelma &a : asennetut) {
            const QString n = normalisoi(a.nimi);
            if (n.size() >= 4 && (n.contains(e) || e.contains(n)))
                return &a;
        }
    }
    return nullptr;
}

QString toimistotiedostonTeksti(const QString &polku)
{
    // .docx ja .odt ovat zip-paketteja, joissa teksti on XML:nä.
    QZipReader z(polku);
    if (!z.isReadable())
        return {};
    const QString paate = QFileInfo(polku).suffix().toLower();
    QByteArray xml = z.fileData(paate == u"odt" ? QStringLiteral("content.xml") : QStringLiteral("word/document.xml"));
    if (xml.isEmpty())
        return {};
    QString t = QString::fromUtf8(xml.left(4 * 1024 * 1024));
    static const RE kappale(QStringLiteral(R"(</(w:p|text:p|text:h)>)"));
    static const RE tagi(QStringLiteral(R"(<[^>]*>)"));
    t.replace(kappale, QStringLiteral("\n"));
    t.replace(tagi, QString());
    t.replace(QStringLiteral("&amp;"), QStringLiteral("&")).replace(QStringLiteral("&lt;"), QStringLiteral("<"))
        .replace(QStringLiteral("&gt;"), QStringLiteral(">")).replace(QStringLiteral("&quot;"), QStringLiteral("\""))
        .replace(QStringLiteral("&apos;"), QStringLiteral("'"));
    return t;
}

// --- Päätös ------------------------------------------------------------------------------------

void paataArvaus(Havainto &h)
{
    QHash<int, int> pisteet;
    for (const Vihje &v : h.vihjeet)
        pisteet[int(v.arvaus)] += v.pisteet;
    if (pisteet.isEmpty()) {
        h.arvaus = Arvaus::Unknown;
        h.varmuus = Varmuus::Unknown;
        h.perustelut = {QStringLiteral("No recognizable clues")};
        return;
    }
    // Vahvin arvaus; tasatilanteessa kaikkiArvaukset()-järjestys ratkaisee.
    int paras = -1, parhaat = -1, toinen = -1, toisenPisteet = 0;
    for (Arvaus a : kaikkiArvaukset()) {
        const int p = pisteet.value(int(a));
        if (p > parhaat) {
            toinen = paras;
            toisenPisteet = parhaat;
            paras = int(a);
            parhaat = p;
        } else if (p > toisenPisteet) {
            toinen = int(a);
            toisenPisteet = p;
        }
    }
    h.arvaus = Arvaus(paras);
    h.varmuus = parhaat >= 60 ? Varmuus::Sure : parhaat >= 30 ? Varmuus::Likely : Varmuus::Guess;

    QList<Vihje> tuki;
    for (const Vihje &v : h.vihjeet)
        if (v.arvaus == h.arvaus)
            tuki.append(v);
    std::stable_sort(tuki.begin(), tuki.end(), [](const Vihje &a, const Vihje &b) { return a.pisteet > b.pisteet; });
    h.perustelut.clear();
    for (const Vihje &v : tuki)
        if (!h.perustelut.contains(v.perustelu))
            h.perustelut.append(v.perustelu);
    // Ristiriita näkyviin: toinen lähes yhtä vahva arvaus.
    if (toinen >= 0 && toisenPisteet > 0 && toisenPisteet * 10 >= parhaat * 7) {
        h.perustelut.append(QStringLiteral("Could also be: %1").arg(arvauksenNimi(Arvaus(toinen)).toLower()));
        if (h.varmuus == Varmuus::Sure)
            h.varmuus = Varmuus::Likely;
    }
}

// --- Konteksti ja tunnistus --------------------------------------------------------------------

QList<AsennettuOhjelma> asennetutOhjelmat()
{
    QList<AsennettuOhjelma> l;
#ifdef Q_OS_WIN
    const QString polku = QStringLiteral("Microsoft/Windows/CurrentVersion/Uninstall");
    const QList<std::pair<QString, QSettings::Format>> juuret{
        {QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE"), QSettings::Registry64Format},
        {QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE"), QSettings::Registry32Format},
        {QStringLiteral("HKEY_CURRENT_USER\\SOFTWARE"), QSettings::Registry64Format},
    };
    QSet<QString> nahdyt;
    for (const auto &[juuri, muoto] : juuret) {
        QSettings s(juuri + u'\\' + QString(polku).replace(u'/', u'\\'), muoto);
        for (const QString &avain : s.childGroups()) {
            s.beginGroup(avain);
            const QString nimi = s.value(QStringLiteral("DisplayName")).toString();
            if (!nimi.isEmpty() && !nahdyt.contains(nimi)) {
                nahdyt.insert(nimi);
                l.append({nimi, s.value(QStringLiteral("DisplayVersion")).toString(),
                          QDate::fromString(s.value(QStringLiteral("InstallDate")).toString(), QStringLiteral("yyyyMMdd"))});
            }
            s.endGroup();
        }
    }
#endif
    return l;
}

Konteksti rakennaKonteksti(const QFileInfoList &sisalto)
{
    Konteksti k;
    for (const QFileInfo &f : sisalto) {
        if (f.isDir())
            k.kansiot.insert(f.fileName().toLower());
        else {
            k.tiedostot.insert(f.fileName().toLower());
            k.koot.insert(f.fileName().toLower(), f.size());
        }
    }
    k.asennetut = asennetutOhjelmat();
    return k;
}

Havainto tunnista(const QFileInfo &fi, const Konteksti &k)
{
    Havainto h;
    h.polku = fi.absoluteFilePath();
    h.nimi = fi.fileName();
    h.kansio = fi.isDir();
    h.koko = h.kansio ? 0 : fi.size();
    h.luotu = fi.birthTime().isValid() ? fi.birthTime() : fi.lastModified();
    h.muokattu = fi.lastModified();
    h.avattu = fi.lastRead();
    const QString paate = fi.suffix().toLower();

    // Kansio: purettu paketti vai muu?
    if (h.kansio) {
        QString paketti;
        for (const QString &p : pakatut())
            if (k.tiedostot.contains(h.nimi.toLower() + u'.' + p))
                paketti = h.nimi + u'.' + p;
        if (!paketti.isEmpty())
            lisaa(h, Arvaus::Folder, 50, QStringLiteral("Extracted from \"%1\" next to it").arg(paketti));
        else
            lisaa(h, Arvaus::Folder, 30, QStringLiteral("Folder"));
        const int maara = int(QDir(h.polku).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).size());
        h.tiedot.append(QStringLiteral("%1 item%2").arg(maara).arg(maara == 1 ? "" : "s"));
        paataArvaus(h);
        return h;
    }

#ifdef Q_OS_WIN
    h.pilvessa = onPilvessa(h.polku);
    const QString zone = k.latausosoitteet.contains(h.polku) ? k.latausosoitteet.value(h.polku) : lueZoneIdentifier(h.polku);
#else
    const QString zone = k.latausosoitteet.value(h.polku);
#endif
    const bool lue = k.lueSisalto && !h.pilvessa;
    if (h.pilvessa)
        h.tiedot.append(QStringLiteral("Cloud-only file: content was not read (it would be downloaded)"));

    // 1. Latausosoite
    if (!zone.isEmpty()) {
        const Latausosoite l = puraZoneIdentifier(zone);
        h.lahde = l.palvelin;
        h.lahdeOsoite = l.osoite;
        h.lahdeSivu = l.sivu;
        h.vihjeet.append(lahteenVihjeet(l.palvelin, paate, k.saannot));
    }

    // 2. Nimi
    h.vihjeet.append(nimenVihjeet(h.nimi));
    static const RE kopio(QStringLiteral(R"(^(.*?)( \(\d+\)| - (copy|kopio)( \(\d+\))?)$)"), I);
    if (const auto m = kopio.match(fi.completeBaseName()); m.hasMatch()) {
        const QString alkuperainen = m.captured(1) + (paate.isEmpty() ? QString() : u'.' + fi.suffix());
        const auto it = k.koot.constFind(alkuperainen.toLower());
        if (it != k.koot.constEnd() && it.value() == h.koko)
            lisaa(h, Arvaus::Copy, 40, QStringLiteral("Same size as \"%1\"").arg(alkuperainen));
        else if (it != k.koot.constEnd())
            h.tiedot.append(QStringLiteral("\"%1\" exists but differs in size").arg(alkuperainen));
    }

    // 3. Tyyppi ja rakenne
    static const QMimeDatabase mimet;
    const QMimeType mime = mimet.mimeTypeForFile(fi, lue ? QMimeDatabase::MatchDefault : QMimeDatabase::MatchExtension);
    if (pakatut().contains(paate)) {
        lisaa(h, Arvaus::Archive, 40, QStringLiteral("Compressed archive (.%1)").arg(paate));
        const QString runko = fi.completeBaseName().endsWith(QLatin1String(".tar"), Qt::CaseInsensitive)
                                  ? fi.completeBaseName().chopped(4)
                                  : fi.completeBaseName();
        if (k.kansiot.contains(runko.toLower())) {
            lisaa(h, Arvaus::Archive, 15, QStringLiteral("Already extracted to folder \"%1\"").arg(runko));
            h.tiedot.append(QStringLiteral("Already extracted to folder \"%1\"").arg(runko));
        }
        if (lue && paate == u"zip") {
            const QString kuvaus = sisallonKuvaus(zipinSisalto(h.polku));
            if (!kuvaus.isEmpty())
                h.tiedot.append(kuvaus);
        }
    } else if (toimistot().contains(paate)) {
        QString laji = mime.comment().isEmpty() ? QStringLiteral(".") + paate : mime.comment();
        if (!laji.endsWith(QLatin1String("document"), Qt::CaseInsensitive))
            laji += QStringLiteral(" document");
        const bool tekstia = paate == u"docx" || paate == u"odt";
        // Tekstistä luettavat: matalampi pohja, jotta kuitti- tai laskusanat voittavat.
        lisaa(h, Arvaus::Document, tekstia ? 20 : 40, laji);
        if (lue && tekstia) {
            const QString teksti = toimistotiedostonTeksti(h.polku);
            if (!teksti.trimmed().isEmpty()) {
                h.sisaltoKatkelma = teksti.simplified().left(600);
                h.vihjeet.append(tekstinVihjeet(teksti.left(20000), k.saannot));
            }
        }
    } else if (mime.name().startsWith(QLatin1String("audio/"))) {
        lisaa(h, Arvaus::Audio, 50, QStringLiteral("Audio file (.%1)").arg(paate));
    } else if (mime.name().startsWith(QLatin1String("video/"))) {
        lisaa(h, Arvaus::Video, 50, QStringLiteral("Video file (.%1)").arg(paate));
    } else if (mime.name().startsWith(QLatin1String("image/"))) {
        lisaa(h, Arvaus::Image, 20, QStringLiteral("Image (.%1)").arg(paate));
        if (lue) {
            QImageReader r(h.polku);
            const QSize s = r.size();
            if (s.isValid()) {
                h.tiedot.append(QStringLiteral("%1 × %2 pixels").arg(s.width()).arg(s.height()));
                if (naytonKoko(s) && (paate == u"png" || paate == u"jpg" || paate == u"jpeg"))
                    lisaa(h, Arvaus::Screenshot, 25, QStringLiteral("Exactly the size of a screen (%1 × %2)").arg(s.width()).arg(s.height()));
            }
        }
    } else if (paate == u"pdf") {
        lisaa(h, Arvaus::Pdf, 15, QStringLiteral("PDF document"));
        if (lue) {
            QPdfDocument pdf;
            const auto virhe = pdf.load(h.polku);
            if (virhe == QPdfDocument::Error::IncorrectPassword) {
                h.tiedot.append(QStringLiteral("Password-protected PDF: text was not read"));
            } else if (virhe == QPdfDocument::Error::None) {
                QString teksti = pdf.metaData(QPdfDocument::MetaDataField::Title).toString() + u'\n'
                                 + pdf.metaData(QPdfDocument::MetaDataField::Subject).toString() + u'\n';
                const QString otsikko = pdf.metaData(QPdfDocument::MetaDataField::Title).toString().trimmed();
                if (!otsikko.isEmpty())
                    h.tiedot.append(QStringLiteral("Title: %1").arg(otsikko));
                for (int s = 0; s < qMin(2, pdf.pageCount()); ++s)
                    teksti += pdf.getAllText(s).text() + u'\n';
                h.tiedot.append(QStringLiteral("%1 page%2").arg(pdf.pageCount()).arg(pdf.pageCount() == 1 ? "" : "s"));
                h.sisaltoKatkelma = teksti.simplified().left(600);
                if (teksti.trimmed().isEmpty())
                    h.tiedot.append(QStringLiteral("No text (scanned or image-only PDF)"));
                h.vihjeet.append(tekstinVihjeet(teksti.left(20000), k.saannot));
            } else {
                h.tiedot.append(QStringLiteral("PDF could not be read"));
            }
        }
    } else if (mime.inherits(QStringLiteral("text/plain"))) {
        lisaa(h, Arvaus::Text, 40, QStringLiteral("Text file (.%1)").arg(paate.isEmpty() ? QStringLiteral("no extension") : paate));
        if (lue) {
            QFile f(h.polku);
            if (f.open(QIODevice::ReadOnly))
                h.sisaltoKatkelma = QString::fromUtf8(f.read(1500));
        }
    }

    // Asennusohjelma: versiotiedot ja onko jo asennettu.
    if (paate == u"exe" || paate == u"msi") {
        QString tuote;
#ifdef Q_OS_WIN
        if (lue && paate == u"msi") {
            const auto [aihe, tekija] = msinTiedot(h.polku);
            tuote = aihe;
            h.valmistaja = tekija;
            if (!aihe.isEmpty())
                h.tiedot.append(tekija.isEmpty() ? aihe : QStringLiteral("%1 by %2").arg(aihe, tekija));
        }
        if (lue) {
            const QString allekirjoitus = allekirjoittaja(h.polku);
            if (!allekirjoitus.isEmpty()) {
                h.tiedot.append(QStringLiteral("Digitally signed by %1").arg(allekirjoitus));
                lisaa(h, Arvaus::Installer, 5, QStringLiteral("Digitally signed by %1").arg(allekirjoitus));
            } else {
                h.tiedot.append(QStringLiteral("Not digitally signed"));
            }
        }
        if (lue && paate == u"exe") {
            const Versiotiedot v = lueVersiotiedot(h.polku);
            tuote = v.tuote.isEmpty() ? v.kuvaus : v.tuote;
            h.valmistaja = v.valmistaja;
            QString kuvaus = v.tuote.isEmpty() ? v.kuvaus : v.tuote;
            if (!kuvaus.isEmpty())
                h.tiedot.append(QStringLiteral("%1%2%3").arg(kuvaus,
                                                             v.valmistaja.isEmpty() ? QString() : QStringLiteral(" by ") + v.valmistaja,
                                                             v.versio.isEmpty() ? QString() : QStringLiteral(", version ") + v.versio));
        }
#endif
        h.tuote = tuote;
        if (const AsennettuOhjelma *a = loydaAsennettu(tuote, h.nimi, k.asennetut)) {
            QString t = QStringLiteral("Already installed: %1").arg(a->nimi);
            if (!a->versio.isEmpty())
                t += QStringLiteral(" (version %1)").arg(a->versio);
            if (a->asennettu.isValid())
                t += QStringLiteral(", installed %1").arg(QLocale(QLocale::English).toString(a->asennettu, QLocale::ShortFormat));
            h.tiedot.prepend(t);
            lisaa(h, Arvaus::Installer, 10, t);
        }
    }

    if (!h.lahde.isEmpty()) {
        const QString ryhma = lahteenRyhma(h.lahde, k.saannot);
        h.tiedot.prepend(ryhma.isEmpty() ? QStringLiteral("Downloaded from %1").arg(h.lahde)
                                         : QStringLiteral("Downloaded from %1 (%2)").arg(h.lahde, ryhma));
    } else if (!zone.isEmpty() || k.lueSisalto) {
        h.tiedot.append(QStringLiteral("No download address (copied, extracted or from an older browser)"));
    }
    h.tiedot.append(kuvaaKoko(h.koko));

    paataArvaus(h);
    return h;
}
