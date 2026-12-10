/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-05
 * Description : an unit-test to check thumbnail creation fallback chain
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "thumbnailcreator_utest.h"

// Qt includes

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QLoggingCategory>
#include <QTest>
#include <QTemporaryDir>

// Local includes

#include "digikam_config.h"
#include "digikam_debug.h"
#include "dimg.h"
#include "dpluginloader.h"
#include "dtestdatadir.h"
#include "metaengine.h"
#include "thumbnailcreator.h"

using namespace Digikam;

QTEST_GUILESS_MAIN(ThumbnailCreatorTest)

namespace
{

int rawEngineMessages        = 0;
int embeddedPreviewAttempts  = 0;
int librawAttemptTraces      = 0;

int cannotCreateWarnings     = 0;
int failedGenerateWarnings   = 0;
int nullThumbnailWarnings    = 0;
int videoPreviewAttempts     = 0;

void thumbnailTestMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if (QLatin1String(context.category) == QLatin1String("digikam.rawengine"))
    {
        ++rawEngineMessages;

        if (message.contains(QLatin1String("loadEmbeddedPreview")))
        {
            ++embeddedPreviewAttempts;
        }
    }

    if (message.contains(QLatin1String("preview with libraw for")))
    {
        ++librawAttemptTraces;
    }

    // these strings are logged in thumbnailcreator.cpp and thumbnailcreator_engine.cpp; rewording them breaks the counters

    if (message.contains(QLatin1String("Cannot create thumbnail for")))
    {
        ++cannotCreateWarnings;
    }

    if (message.contains(QLatin1String("Failed to generate thumbnail for")))
    {
        ++failedGenerateWarnings;
    }

    if (message.contains(QLatin1String("Thumbnail is null for")))
    {
        ++nullThumbnailWarnings;
    }

    if (message.contains(QLatin1String("Trying to load video preview with FFmpeg")) ||
        message.contains(QLatin1String("Video support is not available")))
    {
        ++videoPreviewAttempts;
    }

    qt_message_output(type, context, message);
}

void resetThumbnailCounters()
{
    cannotCreateWarnings   = 0;
    failedGenerateWarnings = 0;
    nullThumbnailWarnings  = 0;
    videoPreviewAttempts   = 0;
}

} // namespace

class TestThumbnailInfoProvider : public ThumbnailInfoProvider
{
public:

    ThumbnailInfo thumbnailInfo(const ThumbnailIdentifier& identifier) override
    {
        ThumbnailInfo info;
        info.filePath     = identifier.filePath;
        info.isAccessible = true;
        info.mimeType     = QLatin1String("image");

        return info;
    }
};

// ---

void ThumbnailCreatorTest::initTestCase()
{
    MetaEngine::initializeExiv2();

    QDir dir(qApp->applicationDirPath());
    qputenv("DK_PLUGIN_PATH", dir.canonicalPath().toUtf8());
    DPluginLoader::instance()->init();

    QVERIFY2(!DPluginLoader::instance()->allPlugins().isEmpty(),
             "Not able to found digiKam plugin in standard paths. Test is aborted...");

    QLoggingCategory::setFilterRules(QLatin1String("digikam.rawengine=true\ndigikam.general=true"));
    qInstallMessageHandler(&thumbnailTestMessageHandler);
}

void ThumbnailCreatorTest::testNonRawFileSkipsRawPreviewAttempt()
{
    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "Cannot create temporary directory");

    QString path            = dir.filePath(QLatin1String("not-an-image.xyz"));
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly), "Cannot create the non-RAW fixture");
    QVERIFY2(file.write("not an image") > 0, "Cannot fill the non-RAW fixture");
    file.close();

    TestThumbnailInfoProvider provider;
    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    creator.setThumbnailInfoProvider(&provider);

    rawEngineMessages       = 0;
    embeddedPreviewAttempts = 0;
    librawAttemptTraces     = 0;

    QImage thumb            = creator.load(ThumbnailIdentifier(path));

    qCDebug(DIGIKAM_TESTS_LOG) << "Raw engine messages seen:" << rawEngineMessages;
    qCDebug(DIGIKAM_TESTS_LOG) << "Libraw attempt traces seen:" << librawAttemptTraces;

    QVERIFY2(thumb.isNull(), "The non-RAW fixture must not produce a thumbnail");
    QCOMPARE(rawEngineMessages, 0);
    QVERIFY2(librawAttemptTraces == 0, "The non-RAW fixture must not reach the libraw attempts");
}

void ThumbnailCreatorTest::testRawFileStillReachesRawPreview()
{
    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "Cannot create temporary directory");

    // A TIFF named with a RAW extension: no Exiv2 preview to extract, so the
    // thumbnail fallback chain must still reach the libraw preview attempts.

    QString path = dir.filePath(QLatin1String("tiff-bytes.dng"));
    QImage frame(64, 48, QImage::Format_RGB32);
    frame.fill(Qt::blue);
    QVERIFY2(frame.save(path, "TIFF"), "Cannot create the RAW-extension fixture");

    TestThumbnailInfoProvider provider;
    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    creator.setThumbnailInfoProvider(&provider);

    rawEngineMessages       = 0;
    embeddedPreviewAttempts = 0;
    librawAttemptTraces     = 0;

    creator.load(ThumbnailIdentifier(path));

    qCDebug(DIGIKAM_TESTS_LOG) << "Embedded preview attempts seen:" << embeddedPreviewAttempts;
    qCDebug(DIGIKAM_TESTS_LOG) << "Libraw attempt traces seen:" << librawAttemptTraces;

    QVERIFY2(embeddedPreviewAttempts > 0,
             "A RAW-extension file must still reach the libraw preview attempts");
    QVERIFY2(librawAttemptTraces == 2,
             "A RAW-extension file must reach both libraw preview attempts");
}

void ThumbnailCreatorTest::testThumbnailFromRawFile()
{
    QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/metadataengine"))
                   .path(QLatin1String("_27A1417.CR2"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping real-RAW thumbnail test.");
    }

    TestThumbnailInfoProvider provider;
    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    creator.setThumbnailInfoProvider(&provider);

    rawEngineMessages   = 0;
    librawAttemptTraces = 0;
    QImage thumb        = creator.load(ThumbnailIdentifier(path));

    qCDebug(DIGIKAM_TESTS_LOG) << "Thumbnail size:" << thumb.size();

    QVERIFY2(!thumb.isNull(), "Cannot create a thumbnail from the RAW test file");
}

void ThumbnailCreatorTest::testAudioFileAttemptsThumbnail()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("test_audio.mp3"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping audio thumbnail test.");
    }

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);

    resetThumbnailCounters();

    const QImage thumb = creator.load(ThumbnailIdentifier(path));

    QVERIFY2(thumb.isNull(), "The audio fixture without a picture must not produce a thumbnail");
    QCOMPARE(videoPreviewAttempts, 1);
    QCOMPARE(cannotCreateWarnings, 1);
    QCOMPARE(nullThumbnailWarnings, 1);
}

void ThumbnailCreatorTest::testAudioCoverThumbnail()
{
#ifndef HAVE_MEDIAPLAYER
    QSKIP("Audio cover thumbnail generation requires media-player support.");
#endif

    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("test_audio_cover.mp3"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping audio cover thumbnail test.");
    }

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    const QImage thumb = creator.load(ThumbnailIdentifier(path));

    QVERIFY2(!thumb.isNull(), "An audio file with an embedded picture must produce a thumbnail");
    const QColor center = thumb.pixelColor(thumb.width() / 2, thumb.height() / 2);
    QVERIFY2(center.blue() > center.red() + 50, "The thumbnail must contain the blue cover image");
}

void ThumbnailCreatorTest::testUnrecognizedFileTypeStillAttemptsGeneration()
{
    // A file whose type is not recognized gets an empty ThumbnailInfo
    // mimeType; generation must still be attempted (and fail noisily), so a
    // classification gap stays visible in the log instead of silently
    // showing the surrogate icon.

    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "Cannot create temporary directory");

    const QString path = dir.filePath(QLatin1String("not-an-image.xyz"));
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly), "Cannot create the fixture");
    QVERIFY2(file.write("not an image") > 0, "Cannot fill the fixture");
    file.close();

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);

    resetThumbnailCounters();

    const QImage thumb = creator.load(ThumbnailIdentifier(path));

    QVERIFY2(thumb.isNull(), "The unrecognized fixture must not produce a thumbnail");
    QVERIFY2(cannotCreateWarnings > 0, "An unrecognized file must still be attempted and warn");
}

void ThumbnailCreatorTest::testImageThumbnailStillGenerated()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("test.png"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping image test.");
    }

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);

    resetThumbnailCounters();

    const QImage thumb = creator.load(ThumbnailIdentifier(path));

    QVERIFY2(!thumb.isNull(), "An image file must still produce a thumbnail");

    QCOMPARE(cannotCreateWarnings,   0);
    QCOMPARE(failedGenerateWarnings, 0);
    QCOMPARE(nullThumbnailWarnings,  0);
}

void ThumbnailCreatorTest::testCorruptImageStillWarns()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("corrupt_jpeg_no_image.jpg"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping corrupt image test.");
    }

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);

    resetThumbnailCounters();

    const QImage thumb = creator.load(ThumbnailIdentifier(path));

    QVERIFY2(thumb.isNull(), "The corrupt image must not produce a thumbnail");

    QCOMPARE(cannotCreateWarnings, 1);
    QCOMPARE(nullThumbnailWarnings, 1);
}

void ThumbnailCreatorTest::testVideoFileIsNotSkipped()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/video/thumbnailer"))
                           .path(QLatin1String("multi-frame-drain.mp4"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping video test.");
    }

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);

    resetThumbnailCounters();

    creator.load(ThumbnailIdentifier(path));
    QCOMPARE(videoPreviewAttempts, 1);
}

void ThumbnailCreatorTest::testVideoThumbnailIsGenerated()
{
#ifndef HAVE_MEDIAPLAYER
    QSKIP("Video thumbnail generation requires media-player support.");
#endif

    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/video/thumbnailer"))
                           .path(QLatin1String("multi-frame-drain.mp4"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping video thumbnail test.");
    }

    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    const QImage thumb = creator.load(ThumbnailIdentifier(path));

    QVERIFY2(!thumb.isNull(), "A video file must still produce a thumbnail");
}

#include "moc_thumbnailcreator_utest.cpp"
