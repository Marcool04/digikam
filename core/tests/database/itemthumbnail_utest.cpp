/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-24
 * Description : unit test for the ThumbnailInfo mime type of database items
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itemthumbnail_utest.h"

// Qt includes

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QLoggingCategory>
#include <QTest>
#include <QTime>

// Local includes

#include "albummanager.h"
#include "coredb.h"
#include "coredbaccess.h"
#include "coredbconstants.h"
#include "coredbthumbinfoprovider.h"
#include "dbengineparameters.h"
#include "digikam_config.h"
#include "digikam_debug.h"
#include "dpluginloader.h"
#include "dtestdatadir.h"
#include "facedbaccess.h"
#include "iteminfo.h"
#include "metaengine.h"
#include "scancontroller.h"
#include "thumbnailcreator.h"
#include "thumbnailinfo.h"
#include "thumbsdbaccess.h"

using namespace Digikam;

QTEST_MAIN(ItemThumbnailTest)

namespace
{

int cannotCreateWarnings  = 0;
int failedGenerateWarnings = 0;
int nullThumbnailWarnings = 0;
int videoPreviewAttempts  = 0;

void itemThumbnailTestMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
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

ItemInfo itemNamed(const QString& name)
{
    const QList<qlonglong> ids = CoreDbAccess().db()->getImageIds(DatabaseItem::Status::Visible);

    for (const qlonglong id : ids)
    {
        const ItemInfo info(id);

        if (info.name() == name)
        {
            return info;
        }
    }

    return ItemInfo();
}

} // namespace

ItemThumbnailTest::ItemThumbnailTest(QObject* const parent)
    : QObject(parent)
{
}

void ItemThumbnailTest::initTestCase()
{
    const QString suffix = QLatin1String("itemthumbnail-utest-")
                         + QTime::currentTime().toString(QLatin1String("hhmmsszzz"));

    m_dbPath = QDir::temp().absoluteFilePath(suffix);

    QVERIFY2(!QDir::temp().exists(suffix), "Temporary database path already exists");

    QDir::temp().mkdir(suffix);
    m_collPath = m_dbPath + QLatin1String("/collection");
    QVERIFY(QDir(m_dbPath).mkdir(QLatin1String("collection")));

    const QString audioSrc = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                               .path(QLatin1String("test_audio.mp3"));
    const QString imageSrc = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                                .path(QLatin1String("test.png"));
    const QString coverSrc = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                                .path(QLatin1String("test_audio_cover.mp3"));

    if (!QFileInfo::exists(audioSrc) || !QFileInfo::exists(imageSrc))
    {
        QSKIP("Test data files not available; skipping item thumbnail test.");
    }

    QVERIFY2(QFile::copy(audioSrc, m_collPath + QLatin1String("/test_audio.mp3")),
             "Cannot copy the audio test file into the test collection");
    QVERIFY2(QFile::copy(imageSrc, m_collPath + QLatin1String("/test.png")),
             "Cannot copy the image test file into the test collection");
    if (QFileInfo::exists(coverSrc))
    {
        QVERIFY2(QFile::copy(coverSrc, m_collPath + QLatin1String("/test_audio_cover.mp3")),
                 "Cannot copy the audio cover test file into the test collection");
    }

    MetaEngine::initializeExiv2();

    QDir dir(qApp->applicationDirPath());
    qputenv("DK_PLUGIN_PATH", dir.canonicalPath().toUtf8());
    DPluginLoader::instance()->init();

    QVERIFY2(!DPluginLoader::instance()->allPlugins().isEmpty(),
             "Not able to find digiKam plugins in standard paths. Test is aborted...");

    DbEngineParameters params;
    params.databaseType          = DbEngineParameters::SQLiteDatabaseType();
    params.setCoreDatabasePath(m_dbPath       + QLatin1String("/digikam-core-test.db"));
    params.setThumbsDatabasePath(m_dbPath     + QLatin1String("/digikam-thumbs-test.db"));
    params.setFaceDatabasePath(m_dbPath       + QLatin1String("/digikam-faces-test.db"));
    params.setSimilarityDatabasePath(m_dbPath + QLatin1String("/digikam-similarity-test.db"));
    params.legacyAndDefaultChecks();

    QVERIFY2(AlbumManager::instance()->setDatabase(params, false, m_collPath, true),
             "Cannot initialize Sqlite database");

    ScanController::instance()->completeCollectionScan();

    QLoggingCategory::setFilterRules(QLatin1String("digikam.general=true"));
    qInstallMessageHandler(&itemThumbnailTestMessageHandler);
}

void ItemThumbnailTest::cleanupTestCase()
{
    qInstallMessageHandler(nullptr);

    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();
    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();

    QDir dir(m_dbPath);
    dir.removeRecursively();
}

void ItemThumbnailTest::testAudioItemMarkedAndAttemptedViaDbProvider()
{
    const ItemInfo info = itemNamed(QLatin1String("test_audio.mp3"));

    QVERIFY2(!info.isNull(), "The scanned audio file is not in the database");
    QCOMPARE(info.category(), DatabaseItem::Category::Audio);
    QCOMPARE(info.thumbnailInfo().mimeType, QLatin1String("audio"));

    ThumbsDbInfoProvider provider;
    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    creator.setThumbnailInfoProvider(&provider);

    resetThumbnailCounters();

    ThumbnailIdentifier identifier;
    identifier.id       = info.id();
    identifier.filePath = info.filePath();

    const QImage thumb = creator.load(identifier);

    QVERIFY2(thumb.isNull(), "The audio fixture without a picture must not produce a thumbnail");
    QCOMPARE(videoPreviewAttempts, 1);
    QCOMPARE(cannotCreateWarnings, 1);
    QCOMPARE(nullThumbnailWarnings, 1);
}

void ItemThumbnailTest::testAudioCoverViaDbProvider()
{
#ifndef HAVE_MEDIAPLAYER
    QSKIP("Audio cover thumbnail generation requires media-player support.");
#endif

    if (!QFileInfo::exists(m_collPath + QLatin1String("/test_audio_cover.mp3")))
    {
        QSKIP("Test data file not available; skipping audio cover thumbnail test.");
    }

    const ItemInfo info = itemNamed(QLatin1String("test_audio_cover.mp3"));
    QVERIFY2(!info.isNull(), "The scanned audio file is not in the database");
    QCOMPARE(info.category(), DatabaseItem::Category::Audio);
    QCOMPARE(info.thumbnailInfo().mimeType, QLatin1String("audio"));

    ThumbsDbInfoProvider provider;
    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    creator.setThumbnailInfoProvider(&provider);

    ThumbnailIdentifier identifier;
    identifier.id       = info.id();
    identifier.filePath = info.filePath();

    const QImage thumb = creator.load(identifier);
    QVERIFY2(!thumb.isNull(), "An audio file with an embedded picture must produce a thumbnail");
    const QColor center = thumb.pixelColor(thumb.width() / 2, thumb.height() / 2);
    QVERIFY2(center.blue() > center.red() + 50, "The thumbnail must contain the blue cover image");
}

void ItemThumbnailTest::testImageItemStillGeneratedViaDbProvider()
{
    const ItemInfo info = itemNamed(QLatin1String("test.png"));

    QVERIFY2(!info.isNull(), "The scanned image file is not in the database");
    QCOMPARE(info.category(), DatabaseItem::Category::Image);
    QCOMPARE(info.thumbnailInfo().mimeType, QLatin1String("image"));

    ThumbsDbInfoProvider provider;
    ThumbnailCreator creator(256, ThumbnailCreator::NoThumbnailStorage);
    creator.setThumbnailInfoProvider(&provider);

    resetThumbnailCounters();

    ThumbnailIdentifier identifier;
    identifier.id       = info.id();
    identifier.filePath = info.filePath();

    const QImage thumb = creator.load(identifier);

    QVERIFY2(!thumb.isNull(), "An image database item must still produce a thumbnail");

    QCOMPARE(cannotCreateWarnings,   0);
    QCOMPARE(failedGenerateWarnings, 0);
    QCOMPARE(nullThumbnailWarnings,  0);
}

#include "moc_itemthumbnail_utest.cpp"
