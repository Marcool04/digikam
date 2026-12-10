/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-18
 * Description : An unit-test to verify Exiv2 tag localization
 *               and language synchronization with digiKam.
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "exiv2language_utest.h"

// Qt includes

#include <QTest>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QLibraryInfo>
#include <QString>
#include <QStringList>

// Local includes

#include "metaengine.h"
#include "digikam_debug.h"

QTEST_GUILESS_MAIN(Exiv2LanguageTest)

using namespace Digikam;

Exiv2LanguageTest::Exiv2LanguageTest(QObject* const parent)
    : QObject(parent)
{
}

void Exiv2LanguageTest::initTestCase()
{
    MetaEngine::initializeExiv2();
    qCDebug(DIGIKAM_TESTS_LOG) << "Using Exiv2 Version:" << MetaEngine::Exiv2Version();
}

void Exiv2LanguageTest::testExiv2UntranslatedLanguageC()
{
    // Force LANGUAGE=C to test untranslated fallback

    MetaEngine::updateExiv2Language(QStringList() << QLatin1String("C"));

    MetaEngine meta;
    QString makeTitle   = meta.getExifTagTitle("Exif.Image.Make");
    qCDebug(DIGIKAM_TESTS_LOG) << "Make tag title with LANGUAGE=C:" << makeTitle;
    QCOMPARE(makeTitle, QString::fromUtf8("Manufacturer"));

    QString modelTitle  = meta.getExifTagTitle("Exif.Image.Model");
    qCDebug(DIGIKAM_TESTS_LOG) << "Model tag title with LANGUAGE=C:" << modelTitle;
    QCOMPARE(modelTitle, QString::fromUtf8("Model"));

    QString artistTitle = meta.getExifTagTitle("Exif.Image.Artist");
    qCDebug(DIGIKAM_TESTS_LOG) << "Artist tag title with LANGUAGE=C:" << artistTitle;
    QCOMPARE(artistTitle, QString::fromUtf8("Artist"));
}

static bool hasExiv2MoCatalog(const QString& lang)
{
    const QString subPath        = QString::fromUtf8("/%1/LC_MESSAGES/exiv2.mo").arg(lang);
    const QStringList searchDirs =
    {
        QStandardPaths::locate(QStandardPaths::AppDataLocation, QString::fromUtf8("locale"), QStandardPaths::LocateDirectory),
        QStandardPaths::locate(QStandardPaths::GenericDataLocation, QString::fromUtf8("locale"), QStandardPaths::LocateDirectory),
        QLibraryInfo::path(QLibraryInfo::PrefixPath) + QString::fromUtf8("/share/locale"),
        QString::fromUtf8("/usr/share/locale"),
        QString::fromUtf8("/usr/local/share/locale")
    };

    for (const QString& dir : searchDirs)
    {
        if (!dir.isEmpty() && QFile::exists(dir + subPath))
        {
            return true;
        }
    }

    return false;
}

void Exiv2LanguageTest::testExiv2TranslatedLanguage()
{
    // Check if French or German exiv2.mo catalog is installed on this system

    bool hasFrench = hasExiv2MoCatalog(QLatin1String("fr"));
    bool hasGerman = hasExiv2MoCatalog(QLatin1String("de"));

    if (!hasFrench && !hasGerman)
    {
        QSKIP("No French or German exiv2.mo translation catalog found on system, skipping translation test.");
    }

    MetaEngine meta;

    if      (hasFrench)
    {
        MetaEngine::updateExiv2Language(QStringList() << QLatin1String("fr"));

        QString makeTitle   = meta.getExifTagTitle("Exif.Image.Make");
        qCDebug(DIGIKAM_TESTS_LOG) << "Make tag title with LANGUAGE=fr:" << makeTitle;
        QCOMPARE(makeTitle, QString::fromUtf8("Constructeur"));

        QString modelTitle  = meta.getExifTagTitle("Exif.Image.Model");
        qCDebug(DIGIKAM_TESTS_LOG) << "Model tag title with LANGUAGE=fr:" << modelTitle;
        QCOMPARE(modelTitle, QString::fromUtf8("Modèle"));

        QString artistTitle = meta.getExifTagTitle("Exif.Image.Artist");
        qCDebug(DIGIKAM_TESTS_LOG) << "Artist tag title with LANGUAGE=fr:" << artistTitle;
        QCOMPARE(artistTitle, QString::fromUtf8("Artiste"));
    }
    else if (hasGerman)
    {
        MetaEngine::updateExiv2Language(QStringList() << QLatin1String("de"));

        QString makeTitle   = meta.getExifTagTitle("Exif.Image.Make");
        qCDebug(DIGIKAM_TESTS_LOG) << "Make tag title with LANGUAGE=de:" << makeTitle;
        QCOMPARE(makeTitle, QString::fromUtf8("Hersteller"));

        QString modelTitle  = meta.getExifTagTitle("Exif.Image.Model");
        qCDebug(DIGIKAM_TESTS_LOG) << "Model tag title with LANGUAGE=de:" << modelTitle;
        QCOMPARE(modelTitle, QString::fromUtf8("Modell"));          // codespell:ignore Modell

        QString artistTitle = meta.getExifTagTitle("Exif.Image.Artist");
        qCDebug(DIGIKAM_TESTS_LOG) << "Artist tag title with LANGUAGE=de:" << artistTitle;
        QCOMPARE(artistTitle, QString::fromUtf8("Künstler"));
    }
}
