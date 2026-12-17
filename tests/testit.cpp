#include "tunnistus.h"
#include "verkkohaku.h"
#include "merkit.h"

#include <QDir>
#include <private/qzipwriter_p.h>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>

namespace {
bool onVihje(const QList<Vihje> &v, Arvaus a)
{
    for (const Vihje &x : v)
        if (x.arvaus == a)
            return true;
    return false;
}

// Pieni zip (tallennettu, ei pakkausta) testejä varten.
QByteArray teeZip(const QStringList &nimet)
{
    QByteArray tiedosto, hakemisto;
    auto u16 = [](QByteArray &b, quint16 v) { b.append(char(v & 0xff)); b.append(char(v >> 8)); };
    auto u32 = [&](QByteArray &b, quint32 v) { u16(b, quint16(v & 0xffff)); u16(b, quint16(v >> 16)); };
    for (const QString &n : nimet) {
        const QByteArray nimi = n.toUtf8();
        const quint32 kohta = quint32(tiedosto.size());
        u32(tiedosto, 0x04034b50); u16(tiedosto, 20); u16(tiedosto, 0x800); u16(tiedosto, 0);
        u16(tiedosto, 0); u16(tiedosto, 0); u32(tiedosto, 0); u32(tiedosto, 0); u32(tiedosto, 0);
        u16(tiedosto, quint16(nimi.size())); u16(tiedosto, 0); tiedosto.append(nimi);
        u32(hakemisto, 0x02014b50); u16(hakemisto, 20); u16(hakemisto, 20); u16(hakemisto, 0x800);
        u16(hakemisto, 0); u16(hakemisto, 0); u16(hakemisto, 0); u32(hakemisto, 0); u32(hakemisto, 0);
        u32(hakemisto, 0); u16(hakemisto, quint16(nimi.size())); u16(hakemisto, 0); u16(hakemisto, 0);
        u16(hakemisto, 0); u16(hakemisto, 0); u32(hakemisto, 0); u32(hakemisto, kohta); hakemisto.append(nimi);
    }
    const quint32 alku = quint32(tiedosto.size());
    tiedosto.append(hakemisto);
    u32(tiedosto, 0x06054b50); u16(tiedosto, 0); u16(tiedosto, 0);
    u16(tiedosto, quint16(nimet.size())); u16(tiedosto, quint16(nimet.size()));
    u32(tiedosto, quint32(hakemisto.size())); u32(tiedosto, alku); u16(tiedosto, 0);
    return tiedosto;
}

void kirjoita(const QString &polku, const QByteArray &data)
{
    QFile f(polku);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

// Pieni PDF PDF:n omalla vakiofontilla (Helvetica): ei tarvitse koneen fontteja (CI:ssä ei ole).
void teePdf(const QString &polku, const QString &teksti)
{
    QByteArray sisalto = "BT /F1 14 Tf 72 760 Td 18 TL ";
    for (QString rivi : teksti.split(u'\n')) {
        rivi.remove(u'(').remove(u')').remove(u'\\');
        sisalto += '(' + rivi.toLatin1() + ") ' ";
    }
    sisalto += "ET";
    const QList<QByteArray> oliot{
        "<< /Type /Catalog /Pages 2 0 R >>",
        "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>",
        "<< /Length " + QByteArray::number(sisalto.size()) + " >>\nstream\n" + sisalto + "\nendstream",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>",
    };
    QByteArray pdf = "%PDF-1.4\n";
    QList<int> kohdat;
    for (int i = 0; i < oliot.size(); ++i) {
        kohdat.append(int(pdf.size()));
        pdf += QByteArray::number(i + 1) + " 0 obj\n" + oliot[i] + "\nendobj\n";
    }
    const int xref = int(pdf.size());
    pdf += "xref\n0 " + QByteArray::number(oliot.size() + 1) + "\n0000000000 65535 f \n";
    for (int k : kohdat)
        pdf += QByteArray::number(k).rightJustified(10, '0') + " 00000 n \n";
    pdf += "trailer\n<< /Size " + QByteArray::number(oliot.size() + 1) + " /Root 1 0 R >>\nstartxref\n"
           + QByteArray::number(xref) + "\n%%EOF\n";
    kirjoita(polku, pdf);
}
} // namespace

class Testit : public QObject {
    Q_OBJECT
private slots:
    void verkkohakuLause()
    {
        Havainto h;
        h.nimi = QStringLiteral("setup_x64.exe");
        QCOMPARE(verkkohaku::hakulause(h), QStringLiteral("setup_x64.exe"));
        h.tuote = QStringLiteral("Sheep Tracker");
        h.valmistaja = QStringLiteral("Innocent Sheep Corporation");
        QCOMPARE(verkkohaku::hakulause(h), QStringLiteral("\"Sheep Tracker\" Innocent Sheep Corporation setup_x64.exe"));
        h.tuote = QStringLiteral("Innocent Sheep Corporation Tracker");  // valmistaja jo tuotteessa
        QCOMPARE(verkkohaku::hakulause(h), QStringLiteral("\"Innocent Sheep Corporation Tracker\" setup_x64.exe"));
        const QUrl u = verkkohaku::osoite(QStringLiteral("\"Sheep & co\" a+b"));
        QCOMPARE(u.host(), QStringLiteral("www.google.com"));
        QCOMPARE(QUrlQuery(u).queryItemValue(QStringLiteral("q"), QUrl::FullyDecoded), QStringLiteral("\"Sheep & co\" a+b"));
    }

    void zoneIdentifier()
    {
        const Latausosoite l = puraZoneIdentifier(QStringLiteral(
            "[ZoneTransfer]\r\nZoneId=3\r\nReferrerUrl=https://www.thomann.de/fi/orders.html\r\n"
            "HostUrl=https://cdn.thomann.de/receipt/123.pdf\r\n"));
        QCOMPARE(l.palvelin, QStringLiteral("cdn.thomann.de"));
        QCOMPARE(l.sivu, QStringLiteral("https://www.thomann.de/fi/orders.html"));
        // about:internet: palvelin otetaan sivun osoitteesta.
        QCOMPARE(puraZoneIdentifier(QStringLiteral("HostUrl=about:internet\nReferrerUrl=https://kela.fi/x")).palvelin,
                 QStringLiteral("kela.fi"));
    }

    void nimet()
    {
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("FocusriteControl-3.18-setup.exe")), Arvaus::Installer));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("installer.msi")), Arvaus::Installer));
        QCOMPARE(nimenVihjeet(QStringLiteral("python-3.13.1-amd64.exe")).first().pisteet, 40);
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("video.mp4.crdownload")), Arvaus::Unfinished));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("Screenshot 2026-12-16 182233.png")), Arvaus::Screenshot));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("Näyttökuva 2026-12-16.png")), Arvaus::Screenshot));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("IMG_20260816_1200.jpg")), Arvaus::Image));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("ohje (1).pdf")), Arvaus::Copy));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("raportti - Kopio.docx")), Arvaus::Copy));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("lasku_12345.pdf")), Arvaus::Invoice));
        QVERIFY(onVihje(nimenVihjeet(QStringLiteral("2412.01234v2.pdf")), Arvaus::Article));
        QVERIFY(!onVihje(nimenVihjeet(QStringLiteral("loma 2026.jpg")), Arvaus::Copy));
    }

    void tekstit()
    {
        const auto v = tekstinVihjeet(QStringLiteral("LASKU\nEräpäivä 1.1.2027\nViitenumero 12345\nIBAN FI12 3456"));
        QVERIFY(onVihje(v, Arvaus::Invoice));
        QVERIFY(!onVihje(v, Arvaus::Receipt));
        // Sanan rajat: "unpaid" ei ole "paid", "public" ei ole "bic".
        const auto r = tekstinVihjeet(QStringLiteral("unpaid public"));
        QVERIFY(!onVihje(r, Arvaus::Receipt));
        QVERIFY(!onVihje(r, Arvaus::Invoice));
        QVERIFY(onVihje(tekstinVihjeet(QStringLiteral("Abstract. We study ... References")), Arvaus::Article));
        QVERIFY(onVihje(tekstinVihjeet(QStringLiteral("Owner's Manual. Safety instructions")), Arvaus::Manual));
    }

    void lahteet()
    {
        QVERIFY(onVihje(lahteenVihjeet(QStringLiteral("www.thomann.de"), QStringLiteral("pdf")), Arvaus::Receipt));
        QVERIFY(onVihje(lahteenVihjeet(QStringLiteral("arxiv.org"), QStringLiteral("pdf")), Arvaus::Article));
        QVERIFY(lahteenVihjeet(QStringLiteral("www.thomann.de"), QStringLiteral("jpg")).isEmpty());
        QCOMPARE(lahteenRyhma(QStringLiteral("www.kvraudio.com")), QStringLiteral("music software or samples"));
        QCOMPARE(lahteenRyhma(QStringLiteral("esimerkki.fi")), QString());
    }

    void zip()
    {
        QTemporaryDir d;
        const QString p = d.filePath(QStringLiteral("pack.zip"));
        kirjoita(p, teeZip({QStringLiteral("Kicks/"), QStringLiteral("Kicks/k1.wav"), QStringLiteral("Kicks/k2.wav"),
                            QStringLiteral("Snare ä.wav"), QStringLiteral("readme.pdf")}));
        const QStringList n = zipinSisalto(p);
        QCOMPARE(n.size(), 5);
        QVERIFY(n.contains(QStringLiteral("Snare ä.wav")));
        QCOMPARE(sisallonKuvaus(n), QStringLiteral("Contains 3 audio files, 1 PDF (4 items in total)"));
        QCOMPARE(sisallonKuvaus({QStringLiteral("Surge XT.vst3/Contents/x64/a.vst3"), QStringLiteral("Surge XT.vst3/b"),
                                  QStringLiteral("Surge XT.clap")}),
                 QStringLiteral("Contains 2 plugins (2 items in total)"));
        kirjoita(d.filePath(QStringLiteral("rikki.zip")), "PK\x03\x04 ei oikea zip");
        QVERIFY(zipinSisalto(d.filePath(QStringLiteral("rikki.zip"))).isEmpty());
    }

    void asennetut()
    {
        const QList<AsennettuOhjelma> l{{QStringLiteral("Focusrite Control"), QStringLiteral("3.18.0"), {}},
                                        {QStringLiteral("Renoise 3.4.4"), QString(), {}}};
        QVERIFY(loydaAsennettu(QString(), QStringLiteral("Focusrite_Control_3.18.exe"), l));
        QVERIFY(loydaAsennettu(QString(), QStringLiteral("Renoise_3_4_4_Demo_x86_64.exe"), l));
        QVERIFY(loydaAsennettu(QStringLiteral("Focusrite Control"), QStringLiteral("x.exe"), l));
        QVERIFY(!loydaAsennettu(QString(), QStringLiteral("setup.exe"), l));
        QVERIFY(!loydaAsennettu(QString(), QStringLiteral("Vital-1.5.5.exe"), l));
    }

    void paatos()
    {
        Havainto h;
        h.vihjeet = {{Arvaus::Invoice, 36, QStringLiteral("a")}, {Arvaus::Receipt, 30, QStringLiteral("b")}};
        paataArvaus(h);
        QCOMPARE(h.arvaus, Arvaus::Invoice);
        QCOMPARE(h.varmuus, Varmuus::Likely);
        QVERIFY(h.perustelut.last().startsWith(QStringLiteral("Could also be: receipt")));

        Havainto t;
        paataArvaus(t);
        QCOMPARE(t.arvaus, Arvaus::Unknown);
        QCOMPARE(t.varmuus, Varmuus::Unknown);
    }

    void saannot()
    {
        QTemporaryDir d;
        const QString p = d.filePath(QStringLiteral("rules.json"));
        kirjoita(p, R"({"words": {"Receipt": ["ostotodistus"]}, "sites": {"shop": ["omakauppa.fi"], "hobby": ["harrastus.fi"]}})");
        Saannot s = oletusSaannot();
        QString virhe;
        QVERIFY(lataaSaannot(p, s, &virhe));
        QVERIFY(onVihje(tekstinVihjeet(QStringLiteral("Tämä on ostotodistus"), s), Arvaus::Receipt));
        QVERIFY(!onVihje(tekstinVihjeet(QStringLiteral("Tämä on ostotodistus")), Arvaus::Receipt));   // oletus ennallaan
        QCOMPARE(lahteenRyhma(QStringLiteral("www.omakauppa.fi"), s), QStringLiteral("shop"));
        QCOMPARE(lahteenRyhma(QStringLiteral("harrastus.fi"), s), QStringLiteral("hobby"));
        QCOMPARE(lahteenRyhma(QStringLiteral("www.thomann.de"), s), QStringLiteral("shop"));   // sisäänrakennetut mukana

        kirjoita(p, "{ rikki");
        Saannot r = oletusSaannot();
        QVERIFY(!lataaSaannot(p, r, &virhe));
        QVERIFY(virhe.contains(QStringLiteral("rules.json")));
        kirjoita(p, R"({"words": {"Kuitti": ["x"]}})");
        QVERIFY(!lataaSaannot(p, r, &virhe));
        QVERIFY(virhe.contains(QStringLiteral("Kuitti")));
        QVERIFY(lataaSaannot(d.filePath(QStringLiteral("ei-ole.json")), r));   // puuttuva = ei omia sääntöjä

        // Pohja on kelvollinen ja latautuu.
        kirjoita(p, saantopohja());
        QVERIFY(lataaSaannot(p, r, &virhe));
    }

    void word()
    {
        QTemporaryDir d;
        const QString p = d.filePath(QStringLiteral("dokumentti.docx"));
        {
            QZipWriter z(p);
            z.addFile(QStringLiteral("word/document.xml"),
                      QByteArray("<w:document><w:body><w:p><w:r><w:t>LASKU</w:t></w:r></w:p>"
                                 "<w:p><w:t>Er\xc3\xa4p\xc3\xa4iv\xc3\xa4 1.1.2027</w:t></w:p>"
                                 "<w:p><w:t>Viitenumero 123 &amp; IBAN</w:t></w:p></w:body></w:document>"));
        }
        QVERIFY(toimistotiedostonTeksti(p).contains(QStringLiteral("Eräpäivä")));
        const Havainto h = tunnista(QFileInfo(p), Konteksti());
        QCOMPARE(h.arvaus, Arvaus::Invoice);
        QVERIFY(h.sisaltoKatkelma.contains(QStringLiteral("& IBAN")));
    }

    void kokonainenKansio()
    {
        QTemporaryDir d;
        auto p = [&](const char *n) { return d.filePath(QString::fromUtf8(n)); };
        teePdf(p("12345.pdf"), QStringLiteral("LASKU\nLaskun numero 12345\nEräpäivä 1.1.2027\nViitenumero 11112\nIBAN FI00 1234"));
        teePdf(p("order.pdf"), QStringLiteral("Thank you for your order\nOrder number 998\nShipping address"));
        kirjoita(p("muistio.txt"), "hei");
        kirjoita(p("muistio (1).txt"), "hei");
        kirjoita(p("pack.zip"), teeZip({QStringLiteral("a.wav")}));
        QDir(d.path()).mkdir(QStringLiteral("pack"));
        kirjoita(p("Focusrite_Control_3.18.exe"), "MZ");
        kirjoita(p("elokuva.mkv.crdownload"), "x");
        kirjoita(p("outo.xyz"), QByteArray("\x00\x01\x02\xff", 4));

        const QFileInfoList sisalto = QDir(d.path()).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot);
        Konteksti k = rakennaKonteksti(sisalto);
        k.asennetut = {{QStringLiteral("Focusrite Control"), QStringLiteral("3.18.0"), {}}};
        k.latausosoitteet.insert(QFileInfo(p("order.pdf")).absoluteFilePath(),
                                 QStringLiteral("HostUrl=https://www.thomann.de/x.pdf"));
        QHash<QString, Havainto> h;
        for (const QFileInfo &f : sisalto)
            h.insert(f.fileName(), tunnista(f, k));

        QCOMPARE(h[QStringLiteral("12345.pdf")].arvaus, Arvaus::Invoice);
        QCOMPARE(h[QStringLiteral("order.pdf")].arvaus, Arvaus::Receipt);
        QCOMPARE(h[QStringLiteral("order.pdf")].varmuus, Varmuus::Sure);
        QCOMPARE(h[QStringLiteral("order.pdf")].lahde, QStringLiteral("www.thomann.de"));
        QCOMPARE(h[QStringLiteral("muistio (1).txt")].arvaus, Arvaus::Copy);
        QCOMPARE(h[QStringLiteral("muistio.txt")].arvaus, Arvaus::Text);
        QCOMPARE(h[QStringLiteral("pack.zip")].arvaus, Arvaus::Archive);
        QVERIFY(h[QStringLiteral("pack.zip")].tiedot.join(u'|').contains(QStringLiteral("Already extracted")));
        QCOMPARE(h[QStringLiteral("pack")].arvaus, Arvaus::Folder);
        QVERIFY(h[QStringLiteral("pack")].perustelut.first().contains(QStringLiteral("pack.zip")));
        QCOMPARE(h[QStringLiteral("Focusrite_Control_3.18.exe")].arvaus, Arvaus::Installer);
        QVERIFY(h[QStringLiteral("Focusrite_Control_3.18.exe")].tiedot.first().startsWith(QStringLiteral("Already installed")));
        QCOMPARE(h[QStringLiteral("elokuva.mkv.crdownload")].arvaus, Arvaus::Unfinished);
        QCOMPARE(h[QStringLiteral("outo.xyz")].arvaus, Arvaus::Unknown);
    }

    void merkitTallessa()
    {
        QTemporaryDir d;
        const QString t = d.filePath(QStringLiteral("marks.json"));
        QHash<QString, Merkinta> m;
        m.insert(QStringLiteral("C:/a.pdf"), {Merkki::Mieti, {}});
        m.insert(QStringLiteral("C:/b.exe"), {Merkki::Siirra, QStringLiteral("D:/Ohjelmat")});
        m.insert(QStringLiteral("C:/c.zip"), {Merkki::Roskakoriin, {}});
        QVERIFY(merkit::tallenna(t, m));
        const auto l = merkit::lataa(t);
        QCOMPARE(l.size(), 3);
        QCOMPARE(l.value(QStringLiteral("C:/a.pdf")).merkki, Merkki::Mieti);
        QCOMPARE(l.value(QStringLiteral("C:/b.exe")).kohde, QStringLiteral("D:/Ohjelmat"));
        QCOMPARE(l.value(QStringLiteral("C:/c.zip")).merkki, Merkki::Roskakoriin);
    }

    void siirtoEiYlikirjoita()
    {
        QTemporaryDir lahde, kohde;
        auto tee = [](const QString &p, const QByteArray &s) {
            QFile f(p);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(s);
        };
        tee(lahde.filePath(QStringLiteral("lasku.pdf")), "uusi");
        tee(kohde.filePath(QStringLiteral("lasku.pdf")), "vanha");
        QCOMPARE(merkit::vapaaNimi(kohde.path(), QStringLiteral("lasku.pdf")), QStringLiteral("lasku (2).pdf"));
        QCOMPARE(merkit::vapaaNimi(kohde.path(), QStringLiteral("muu.pdf")), QStringLiteral("muu.pdf"));
        const merkit::Toimenpide t = merkit::siirra(lahde.filePath(QStringLiteral("lasku.pdf")), kohde.path());
        QVERIFY(t.ok);
        QCOMPARE(QFileInfo(t.minne).fileName(), QStringLiteral("lasku (2).pdf"));
        QFile vanha(kohde.filePath(QStringLiteral("lasku.pdf")));
        QVERIFY(vanha.open(QIODevice::ReadOnly));
        QCOMPARE(vanha.readAll(), QByteArray("vanha"));   // ei ylikirjoitettu
        QVERIFY(!QFileInfo::exists(lahde.filePath(QStringLiteral("lasku.pdf"))));
        // Palautus: takaisin alkuperäiseen paikkaan.
        QString virhe;
        QVERIFY(merkit::palauta(t, &virhe));
        QVERIFY(QFileInfo::exists(lahde.filePath(QStringLiteral("lasku.pdf"))));
        QVERIFY(!QFileInfo::exists(t.minne));
        // Samaan kansioon ei siirretä.
        QVERIFY(!merkit::siirra(lahde.filePath(QStringLiteral("lasku.pdf")), lahde.path()).ok);
    }
};

QTEST_MAIN(Testit)
#include "testit.moc"
