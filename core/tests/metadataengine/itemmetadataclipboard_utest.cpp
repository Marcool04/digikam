/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-28
 * Description : unit-test to verify ItemMetadataClipboard operations,
 *               whitelist/blacklist rules, type preservation, merge semantics,
 *               and capability filtering.
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itemmetadataclipboard_utest.h"

// Qt includes

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QMimeDatabase>
#include <QScopedPointer>
#include <QTemporaryDir>
#include <QTest>
#include <QApplication>
#include <QClipboard>
#include <QMimeData>

// Local includes

#include "digikam_debug.h"
#include "dmetadata.h"
#include "metaengine.h"
#include "itemmetadataclipboard.h"
#include "template.h"

using namespace Digikam;

QTEST_MAIN(ItemMetadataClipboardTest)

ItemMetadataClipboardTest::ItemMetadataClipboardTest(QObject* const parent)
    : QObject(parent)
{
}

void ItemMetadataClipboardTest::initTestCase()
{
    MetaEngine::initializeExiv2();
    qCDebug(DIGIKAM_TESTS_LOG) << "Using Exiv2 Version:" << MetaEngine::Exiv2Version();
}

void ItemMetadataClipboardTest::cleanup()
{
    ItemMetadataClipboard::instance()->clear();
}

void ItemMetadataClipboardTest::testWhitelistAndBlacklistRules()
{
    // Whitelist allowed descriptive and attribution tags
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.Artist")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.Copyright")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.ImageDescription")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.DocumentName")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.UserComment")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.DateTimeOriginal")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.SubSecTimeOriginal")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.DateTimeDigitized")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.SubSecTimeDigitized")));

    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.Caption")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.Headline")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.Byline")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.BylineTitle")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.Credit")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.Source")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.City")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.CountryName")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Iptc.Application2.Keywords")));

    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.dc.title")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.dc.description")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.dc.creator")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.dc.rights")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.dc.subject")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.xmpRights.UsageTerms")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.photoshop.Headline")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.photoshop.Credit")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.photoshop.City")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.photoshop.State")));
    QVERIFY(ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.photoshop.Country")));

    // Strictly forbidden: file modification time (Exif.Image.DateTime writes a lie about target)
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.DateTime")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.tiff.DateTime")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.xmp.ModifyDate")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.xmp.CreateDate")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.xmp.MetadataDate")));

    // Forbidden: Camera / Hardware properties
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.Make")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Image.Model")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.FNumber")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.ExposureTime")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.FocalLength")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.ISOSpeedRatings")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.Flash")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Photo.WhiteBalance")));

    // Forbidden: Makernotes
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.MakerNote.Offset")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Canon.LensType")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Nikon3.RetouchHistory")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Sony1.PreviewImage")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Olympus.BodyFirmwareVersion")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Panasonic.FacesDetected")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Fujifilm.FilmMode")));

    // Forbidden: Video / Audio specific tags
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.video.FileSize")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Xmp.video.Duration")));

    // Forbidden: Unlisted random tags (whitelist is the sole authority)
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Exif.Unknown.FakeTag")));
    QVERIFY(!ItemMetadataClipboard::isTagAllowed(QLatin1String("Random.Key.Value")));
}

void ItemMetadataClipboardTest::testWhitelistRoundTrip()
{
    ItemMetadataClipboard* const clipboard = ItemMetadataClipboard::instance();
    QVERIFY(!clipboard->hasData());

    DMetadata srcMeta;

    // Set whitelisted tags
    srcMeta.setExifTagString("Exif.Image.Artist", QLatin1String("Test Artist"));
    srcMeta.setExifTagString("Exif.Image.Copyright", QLatin1String("(C) 2026 Test"));
    srcMeta.setIptcTagString("Iptc.Application2.Headline", QLatin1String("Breaking News"));

    // Set blacklisted tag in source
    srcMeta.setExifTagString("Exif.Image.Make", QLatin1String("Canon"));
    srcMeta.setExifTagString("Exif.Image.DateTime", QLatin1String("2020:01:01 00:00:00"));

    clipboard->copy(srcMeta);
    QVERIFY(clipboard->hasData());

    DMetadata::TagsMap tags = clipboard->metadataTags();
    QVERIFY(tags.contains(QLatin1String("Exif.Image.Artist")));
    QVERIFY(tags.contains(QLatin1String("Exif.Image.Copyright")));
    QVERIFY(tags.contains(QLatin1String("Iptc.Application2.Headline")));

    // Ensure forbidden tags were filtered out during copy
    QVERIFY(!tags.contains(QLatin1String("Exif.Image.Make")));
    QVERIFY(!tags.contains(QLatin1String("Exif.Image.DateTime")));

    // Apply to clean target
    DMetadata targetMeta;

    QStringList selectedTags = QStringList() << QLatin1String("Exif.Image.Artist")
                                             << QLatin1String("Exif.Image.Copyright")
                                             << QLatin1String("Iptc.Application2.Headline");

    QVERIFY(clipboard->applyMetadata(targetMeta, selectedTags));

    QCOMPARE(targetMeta.getExifTagString("Exif.Image.Artist"), QLatin1String("Test Artist"));
    QCOMPARE(targetMeta.getExifTagString("Exif.Image.Copyright"), QLatin1String("(C) 2026 Test"));
    QCOMPARE(targetMeta.getIptcTagString("Iptc.Application2.Headline"), QLatin1String("Breaking News"));
}

void ItemMetadataClipboardTest::testTypePreservation()
{
    ItemMetadataClipboard* const clipboard = ItemMetadataClipboard::instance();

    DMetadata srcMeta;

    // 1. GPS coordinates double precision (not ASCII string)
    const double expectedAlt = 312.5;
    const double expectedLat = 48.85837;
    const double expectedLon = 2.294481;
    srcMeta.setGPSInfo(expectedAlt, expectedLat, expectedLon);

    // 2. Date and time synchronization
    QDateTime expectedDt(QDate(2026, 7, 24), QTime(18, 45, 12));
    srcMeta.setImageDateTime(expectedDt, false);

    // 3. XMP LangAlt with language qualifier
    srcMeta.setXmpTagStringLangAlt("Xmp.dc.title", QLatin1String("English Title"), QLatin1String("x-default"));

    // Copy to clipboard
    clipboard->copy(srcMeta);
    QVERIFY(clipboard->hasData());

    // Apply to target
    DMetadata targetMeta;

    QStringList selectedTags = QStringList() << QLatin1String("Exif.GPSInfo.GPSLatitude")
                                             << QLatin1String("Exif.GPSInfo.GPSLongitude")
                                             << QLatin1String("Exif.GPSInfo.GPSAltitude")
                                             << QLatin1String("Exif.Photo.DateTimeOriginal")
                                             << QLatin1String("Xmp.dc.title");

    QVERIFY(clipboard->applyMetadata(targetMeta, selectedTags));

    // Verify GPS preservation
    double alt = 0.0, lat = 0.0, lon = 0.0;
    QVERIFY(targetMeta.getGPSInfo(alt, lat, lon));
    QVERIFY(qAbs(lat - expectedLat) < 0.0001);
    QVERIFY(qAbs(lon - expectedLon) < 0.0001);
    QCOMPARE(alt, expectedAlt);

    // Verify Date preservation
    QDateTime targetDt = targetMeta.getItemDateTime();
    QCOMPARE(targetDt, expectedDt);

    // Verify XMP LangAlt / Title preservation
    CaptionsMap titles = targetMeta.getItemTitles();
    QVERIFY(!titles.isEmpty());
    QCOMPARE(titles.value(QLatin1String("x-default")).caption, QLatin1String("English Title"));
}

void ItemMetadataClipboardTest::testMergeSemantics()
{
    ItemMetadataClipboard* const clipboard = ItemMetadataClipboard::instance();

    // Setup source with new description and artist
    DMetadata srcMeta;
    srcMeta.setExifTagString("Exif.Image.Artist", QLatin1String("New Photographer"));
    srcMeta.setExifTagString("Exif.Image.Copyright", QLatin1String("2026 New Rights"));

    clipboard->copy(srcMeta);
    QVERIFY(clipboard->hasData());

    // Setup target with preexisting camera hardware and document name
    DMetadata targetMeta;
    targetMeta.setExifTagString("Exif.Image.Make", QLatin1String("Nikon Corporation"));
    targetMeta.setExifTagString("Exif.Image.Model", QLatin1String("NIKON D850"));
    targetMeta.setExifTagString("Exif.Image.DocumentName", QLatin1String("OriginalDoc.jpg"));
    targetMeta.setXmpTagString("Xmp.photoshop.Credit", QLatin1String("Original Agency"));

    // Paste only Artist and Copyright
    QStringList selectedTags = QStringList() << QLatin1String("Exif.Image.Artist")
                                             << QLatin1String("Exif.Image.Copyright");

    QVERIFY(clipboard->applyMetadata(targetMeta, selectedTags));

    // Verify selected tags updated
    QCOMPARE(targetMeta.getExifTagString("Exif.Image.Artist"), QLatin1String("New Photographer"));
    QCOMPARE(targetMeta.getExifTagString("Exif.Image.Copyright"), QLatin1String("2026 New Rights"));

    // Verify unselected tags and hardware tags in target were preserved untouched!
    QCOMPARE(targetMeta.getExifTagString("Exif.Image.Make"), QLatin1String("Nikon Corporation"));
    QCOMPARE(targetMeta.getExifTagString("Exif.Image.Model"), QLatin1String("NIKON D850"));
    QCOMPARE(targetMeta.getExifTagString("Exif.Image.DocumentName"), QLatin1String("OriginalDoc.jpg"));
    QCOMPARE(targetMeta.getXmpTagString("Xmp.photoshop.Credit"), QLatin1String("Original Agency"));
}

void ItemMetadataClipboardTest::testCapabilityFiltering()
{
    QMimeDatabase mimeDB;
    QString videoMime = mimeDB.mimeTypeForFile(QLatin1String("dummy.mp4")).name();
    QVERIFY(videoMime.startsWith(QLatin1String("video/")));

    QString audioMime = mimeDB.mimeTypeForFile(QLatin1String("dummy.mp3")).name();
    QVERIFY(audioMime.startsWith(QLatin1String("audio/")));

    ItemMetadataClipboard* const clipboard = ItemMetadataClipboard::instance();

    DMetadata srcMeta;
    srcMeta.setExifTagString("Exif.Image.Artist", QLatin1String("Artist"));
    clipboard->copy(srcMeta);
    QVERIFY(clipboard->hasData());

    // If an unsupported video file is in targets, applyMetadata skips it cleanly without crashing
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    QString videoFile = tempDir.filePath(QLatin1String("test.mp4"));
    QFile file(videoFile);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("dummy video data");
    file.close();

    QStringList targetFiles = QStringList() << videoFile;
    clipboard->applyMetadata(targetFiles, QStringList() << QLatin1String("Exif.Image.Artist"));

    // File content remains uncorrupted
    QCOMPARE(file.size(), 16);
}

void ItemMetadataClipboardTest::testFileRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    QString srcPath = tempDir.filePath(QLatin1String("src.jpg"));
    QString dstPath = tempDir.filePath(QLatin1String("dst.jpg"));

    // Create real JPEG images
    QImage img(64, 64, QImage::Format_RGB32);
    img.fill(Qt::blue);
    QVERIFY(img.save(srcPath, "JPEG"));
    QVERIFY(img.save(dstPath, "JPEG"));

    // Write source metadata to src.jpg
    {
        DMetadata meta;
        QVERIFY(meta.load(srcPath));
        meta.setExifTagString("Exif.Image.Artist", QLatin1String("File Test Artist"));
        meta.setExifTagString("Exif.Image.Copyright", QLatin1String("(C) 2026 RoundTrip"));
        meta.setIptcTagString("Iptc.Application2.Headline", QLatin1String("File Headline"));
        meta.setImageDateTime(QDateTime(QDate(2026, 5, 20), QTime(10, 15, 0)), false);
        QVERIFY(meta.applyChanges());
    }

    ItemMetadataClipboard* const clipboard = ItemMetadataClipboard::instance();
    clipboard->copy(srcPath);
    QVERIFY(clipboard->hasData());

    QStringList selectedTags = QStringList() << QLatin1String("Exif.Image.Artist")
                                             << QLatin1String("Exif.Image.Copyright")
                                             << QLatin1String("Iptc.Application2.Headline")
                                             << QLatin1String("Exif.Photo.DateTimeOriginal");

    clipboard->applyMetadata(QStringList() << dstPath, selectedTags);

    // Verify persisted metadata in dst.jpg
    {
        DMetadata verifyMeta;
        QVERIFY(verifyMeta.load(dstPath));
        QCOMPARE(verifyMeta.getExifTagString("Exif.Image.Artist"), QLatin1String("File Test Artist"));
        QCOMPARE(verifyMeta.getExifTagString("Exif.Image.Copyright"), QLatin1String("(C) 2026 RoundTrip"));
        QCOMPARE(verifyMeta.getIptcTagString("Iptc.Application2.Headline"), QLatin1String("File Headline"));
        QCOMPARE(verifyMeta.getItemDateTime(), QDateTime(QDate(2026, 5, 20), QTime(10, 15, 0)));
    }
}

void ItemMetadataClipboardTest::testFormattedTextAndClipboard()
{
    ItemMetadataClipboard* const cb = ItemMetadataClipboard::instance();
    cb->clear();

    DMetadata meta;
    meta.setExifTagString("Exif.Image.Artist", QLatin1String("Test Artist"));
    meta.setExifTagString("Exif.Image.Copyright", QLatin1String("(C) 2026 Test"));
    meta.setIptcTagString("Iptc.Application2.Headline", QLatin1String("Morning Sunrise"));

    cb->copy(meta);
    QVERIFY(cb->hasData());

    QString text = cb->formattedText();
    QVERIFY(!text.isEmpty());
    QVERIFY(text.contains(QLatin1String("--- digiKam Metadata ---")));
    QVERIFY(text.contains(QLatin1String("Exif.Image.Artist: Test Artist")));
    QVERIFY(text.contains(QLatin1String("Morning Sunrise")));

    QClipboard* const sysClipboard = QApplication::clipboard();

    if (sysClipboard)
    {
        const QMimeData* const mime = sysClipboard->mimeData();
        QVERIFY(mime != nullptr);
        QVERIFY(mime->hasText());
        QCOMPARE(mime->text(), text);
    }
}

#include "moc_itemmetadataclipboard_utest.cpp"
