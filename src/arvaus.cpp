#include "arvaus.h"

QString arvauksenNimi(Arvaus a)
{
    switch (a) {
    case Arvaus::Installer: return QStringLiteral("Installer");
    case Arvaus::Archive: return QStringLiteral("Archive");
    case Arvaus::Receipt: return QStringLiteral("Receipt");
    case Arvaus::Invoice: return QStringLiteral("Invoice");
    case Arvaus::Manual: return QStringLiteral("Manual");
    case Arvaus::Article: return QStringLiteral("Article");
    case Arvaus::Official: return QStringLiteral("Official letter or contract");
    case Arvaus::Pdf: return QStringLiteral("PDF");
    case Arvaus::Screenshot: return QStringLiteral("Screenshot");
    case Arvaus::Image: return QStringLiteral("Image");
    case Arvaus::Audio: return QStringLiteral("Audio");
    case Arvaus::Video: return QStringLiteral("Video");
    case Arvaus::Document: return QStringLiteral("Document");
    case Arvaus::Text: return QStringLiteral("Text file");
    case Arvaus::Unfinished: return QStringLiteral("Unfinished download");
    case Arvaus::Copy: return QStringLiteral("Copy");
    case Arvaus::Folder: return QStringLiteral("Folder");
    case Arvaus::Unknown: return QStringLiteral("Unknown");
    }
    return {};
}

QString ryhmanNimi(Arvaus a)
{
    switch (a) {
    case Arvaus::Installer: return QStringLiteral("Installers");
    case Arvaus::Archive: return QStringLiteral("Archives");
    case Arvaus::Receipt: return QStringLiteral("Receipts");
    case Arvaus::Invoice: return QStringLiteral("Invoices");
    case Arvaus::Manual: return QStringLiteral("Manuals");
    case Arvaus::Article: return QStringLiteral("Articles");
    case Arvaus::Official: return QStringLiteral("Letters & contracts");
    case Arvaus::Pdf: return QStringLiteral("Other PDFs");
    case Arvaus::Screenshot: return QStringLiteral("Screenshots");
    case Arvaus::Image: return QStringLiteral("Images");
    case Arvaus::Audio: return QStringLiteral("Audio");
    case Arvaus::Video: return QStringLiteral("Video");
    case Arvaus::Document: return QStringLiteral("Documents");
    case Arvaus::Text: return QStringLiteral("Text files");
    case Arvaus::Unfinished: return QStringLiteral("Unfinished downloads");
    case Arvaus::Copy: return QStringLiteral("Copies");
    case Arvaus::Folder: return QStringLiteral("Folders");
    case Arvaus::Unknown: return QStringLiteral("Unknown");
    }
    return {};
}

QString varmuudenNimi(Varmuus v)
{
    switch (v) {
    case Varmuus::Sure: return QStringLiteral("sure");
    case Varmuus::Likely: return QStringLiteral("likely");
    case Varmuus::Guess: return QStringLiteral("guess");
    case Varmuus::Unknown: return QStringLiteral("unknown");
    }
    return {};
}

const QList<Arvaus> &kaikkiArvaukset()
{
    static const QList<Arvaus> l{
        Arvaus::Installer, Arvaus::Archive, Arvaus::Unfinished, Arvaus::Copy,   Arvaus::Receipt,
        Arvaus::Invoice,   Arvaus::Official, Arvaus::Manual,    Arvaus::Article, Arvaus::Pdf,
        Arvaus::Document,  Arvaus::Text,     Arvaus::Screenshot, Arvaus::Image,  Arvaus::Audio,
        Arvaus::Video,     Arvaus::Folder,   Arvaus::Unknown,
    };
    return l;
}
