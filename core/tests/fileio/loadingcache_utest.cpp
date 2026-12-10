/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-08-25
 * Description : unit test for LoadingCache failed-thumbnail marker lifecycle
 *
 * SPDX-FileCopyrightText: 2026 by Mark Cockram <kde at cockram dot me>
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "loadingcache_utest.h"

// Qt includes

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QLoggingCategory>
#include <QTemporaryDir>
#include <QTest>

// Local includes

#include "digikam_debug.h"
#include "dpluginloader.h"
#include "dtestdatadir.h"
#include "loadingcache.h"
#include "loadingdescription.h"
#include "metaengine.h"
#include "thumbnailinfo.h"
#include "thumbnailloadthread.h"

using namespace Digikam;

QTEST_GUILESS_MAIN(LoadingCacheTest)

namespace
{

int failedLoadWarnings = 0;
int markerHitLogs      = 0;

void loadingCacheTestMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    // these strings are logged in thumbnailcreator.cpp and thumbnailtask.cpp; rewording them breaks the counters

    if (message.contains(QLatin1String("Thumbnail is null for")))
    {
        ++failedLoadWarnings;
    }

    if (message.contains(QLatin1String("answering with a null thumbnail")))
    {
        ++markerHitLogs;
    }

    qt_message_output(type, context, message);
}

} // namespace

LoadingCacheTest::LoadingCacheTest(QObject* const parent)
    : QObject(parent)
{
}

void LoadingCacheTest::initTestCase()
{
    ThumbnailLoadThread::initializeNoThumbnailStorage();

    MetaEngine::initializeExiv2();

    QDir dir(qApp->applicationDirPath());
    qputenv("DK_PLUGIN_PATH", dir.canonicalPath().toUtf8());
    DPluginLoader::instance()->init();

    QVERIFY2(!DPluginLoader::instance()->allPlugins().isEmpty(),
             "Not able to find digiKam plugins in standard paths. Test is aborted...");

    QLoggingCategory::setFilterRules(QLatin1String("digikam.general=true"));
    qInstallMessageHandler(&loadingCacheTestMessageHandler);

    LoadingCache* const cache = LoadingCache::cache();
    LoadingCache::CacheLock lock(cache);
    cache->removeThumbnails();
}

void LoadingCacheTest::cleanupTestCase()
{
    qInstallMessageHandler(nullptr);

    LoadingCache::cleanUp();
}

void LoadingCacheTest::testPutAndQuery()
{
    LoadingCache* const cache = LoadingCache::cache();
    LoadingCache::CacheLock lock(cache);

    const QString key  = QLatin1String("thumb-key-1");
    const QString path = QLatin1String("/test/image.jpg");

    QVERIFY(!cache->hasFailedThumbnail(key));

    cache->putFailedThumbnail(key, path);
    QVERIFY(cache->hasFailedThumbnail(key));

    QVERIFY(!cache->hasFailedThumbnail(QLatin1String("thumb-key-other")));

    cache->removeThumbnails();
}

void LoadingCacheTest::testRemoveSingleKey()
{
    LoadingCache* const cache = LoadingCache::cache();
    LoadingCache::CacheLock lock(cache);

    const QString keyA = QLatin1String("thumb-key-a");
    const QString keyB = QLatin1String("thumb-key-b");
    const QString path = QLatin1String("/test/single.jpg");

    cache->putFailedThumbnail(keyA, path);
    cache->putFailedThumbnail(keyB, path);

    QVERIFY(cache->hasFailedThumbnail(keyA));
    QVERIFY(cache->hasFailedThumbnail(keyB));

    cache->removeThumbnail(keyA);
    QVERIFY(!cache->hasFailedThumbnail(keyA));
    QVERIFY(cache->hasFailedThumbnail(keyB));

    cache->removeThumbnails();
}

void LoadingCacheTest::testRemoveAll()
{
    LoadingCache* const cache = LoadingCache::cache();
    LoadingCache::CacheLock lock(cache);

    const QString key1 = QLatin1String("thumb-all-1");
    const QString key2 = QLatin1String("thumb-all-2");

    cache->putFailedThumbnail(key1, QLatin1String("/test/a.jpg"));
    cache->putFailedThumbnail(key2, QLatin1String("/test/b.jpg"));

    QVERIFY(cache->hasFailedThumbnail(key1));
    QVERIFY(cache->hasFailedThumbnail(key2));

    cache->removeThumbnails();

    QVERIFY(!cache->hasFailedThumbnail(key1));
    QVERIFY(!cache->hasFailedThumbnail(key2));
}

void LoadingCacheTest::testNotifyFileChanged()
{
    LoadingCache* const cache = LoadingCache::cache();

    const QString keyChanged   = QLatin1String("thumb-changed");
    const QString keyUntouched = QLatin1String("thumb-untouched");
    const QString pathChanged  = QLatin1String("/test/changed.jpg");
    const QString pathOther    = QLatin1String("/test/other.jpg");

    {
        LoadingCache::CacheLock lock(cache);

        cache->putFailedThumbnail(keyChanged,   pathChanged);
        cache->putFailedThumbnail(keyUntouched, pathOther);

        QVERIFY(cache->hasFailedThumbnail(keyChanged));
        QVERIFY(cache->hasFailedThumbnail(keyUntouched));
    }

    {
        LoadingCache::CacheLock lock(cache);

        // under CacheLock like in production; notify = false emits no signal

        cache->notifyFileChanged(pathChanged, false);
    }

    {
        LoadingCache::CacheLock lock(cache);

        QVERIFY(!cache->hasFailedThumbnail(keyChanged));
        QVERIFY(cache->hasFailedThumbnail(keyUntouched));

        cache->removeThumbnails();
    }
}

void LoadingCacheTest::testMultipleKeysPerFilePath()
{
    LoadingCache* const cache = LoadingCache::cache();

    const QString path = QLatin1String("/test/multi.jpg");
    const QString key1 = QLatin1String("thumb-multi-1");
    const QString key2 = QLatin1String("thumb-multi-2");
    const QString key3 = QLatin1String("thumb-multi-3");

    {
        LoadingCache::CacheLock lock(cache);

        cache->putFailedThumbnail(key1, path);
        cache->putFailedThumbnail(key2, path);
        cache->putFailedThumbnail(key3, QLatin1String("/test/unrelated.jpg"));

        QVERIFY(cache->hasFailedThumbnail(key1));
        QVERIFY(cache->hasFailedThumbnail(key2));
        QVERIFY(cache->hasFailedThumbnail(key3));
    }

    {
        LoadingCache::CacheLock lock(cache);

        cache->notifyFileChanged(path, false);
    }

    {
        LoadingCache::CacheLock lock(cache);

        QVERIFY(!cache->hasFailedThumbnail(key1));
        QVERIFY(!cache->hasFailedThumbnail(key2));
        QVERIFY(cache->hasFailedThumbnail(key3));

        cache->removeThumbnails();
    }
}

void LoadingCacheTest::testEmptyFilePath()
{
    LoadingCache* const cache = LoadingCache::cache();
    LoadingCache::CacheLock lock(cache);

    const QString key = QLatin1String("thumb-empty-path");

    cache->putFailedThumbnail(key, QString());
    QVERIFY(cache->hasFailedThumbnail(key));

    cache->removeThumbnail(key);
    QVERIFY(!cache->hasFailedThumbnail(key));
}

void LoadingCacheTest::testFailedThumbnailIsMarkedAfterOnePipelineRun()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("corrupt_jpeg_no_image.jpg"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping failed-thumbnail test.");
    }

    ThumbnailLoadThread thread;
    thread.setPixmapRequested(false);
    thread.setThumbnailSize(128);

    ThumbnailImageCatcher catcher(&thread);

    LoadingCache* const cache = LoadingCache::cache();
    {
        LoadingCache::CacheLock lock(cache);
        cache->removeThumbnails();
    }

    const ThumbnailIdentifier identifier(path);

    failedLoadWarnings = 0;
    markerHitLogs      = 0;

    thread.find(identifier, 128);
    const QString cacheKey      = thread.lastDescriptions().constLast().cacheKey();

    QCOMPARE(catcher.enqueue(), 1);
    const QList<QImage> results = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(results.first().isNull());
    QCOMPARE(failedLoadWarnings, 1);
    QCOMPARE(markerHitLogs, 0);

    {
        LoadingCache::CacheLock lock(cache);
        QVERIFY(cache->hasFailedThumbnail(cacheKey));
    }
}

void LoadingCacheTest::testRepeatedFailedRequestsSkipThePipeline()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("corrupt_jpeg_no_image.jpg"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping failed-thumbnail test.");
    }

    ThumbnailLoadThread thread;
    thread.setPixmapRequested(false);
    thread.setThumbnailSize(128);

    ThumbnailImageCatcher catcher(&thread);

    LoadingCache* const cache = LoadingCache::cache();
    {
        LoadingCache::CacheLock lock(cache);
        cache->removeThumbnails();
    }

    const ThumbnailIdentifier identifier(path);

    thread.find(identifier, 128);
    const QString cacheKey = thread.lastDescriptions().constLast().cacheKey();

    QCOMPARE(catcher.enqueue(), 1);
    QList<QImage> results  = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(results.first().isNull());

    failedLoadWarnings = 0;
    markerHitLogs      = 0;

    for (int i = 0 ; i < 2 ; ++i)
    {
        thread.find(identifier, 128);
        QCOMPARE(catcher.enqueue(), 1);
        results = catcher.waitForThumbnails();

        QCOMPARE(results.size(), 1);
        QVERIFY(results.first().isNull());
    }

    qCDebug(DIGIKAM_TESTS_LOG) << "Failed load warnings on repeats:" << failedLoadWarnings
                               << "marker-hit logs:" << markerHitLogs;

    QCOMPARE(failedLoadWarnings, 0);
    QCOMPARE(markerHitLogs, 2);

    {
        LoadingCache::CacheLock lock(cache);
        QVERIFY(cache->hasFailedThumbnail(cacheKey));
    }
}

void LoadingCacheTest::testValidThumbnailIsCreatedAndCached()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("test.png"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping valid-thumbnail test.");
    }

    ThumbnailLoadThread thread;
    thread.setPixmapRequested(false);
    thread.setThumbnailSize(128);

    ThumbnailImageCatcher catcher(&thread);

    LoadingCache* const cache = LoadingCache::cache();
    {
        LoadingCache::CacheLock lock(cache);
        cache->removeThumbnails();
    }

    const ThumbnailIdentifier identifier(path);

    thread.find(identifier, 128);
    const QString cacheKey      = thread.lastDescriptions().constLast().cacheKey();

    QCOMPARE(catcher.enqueue(), 1);
    const QList<QImage> results = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(!results.first().isNull());

    {
        LoadingCache::CacheLock lock(cache);
        QVERIFY(cache->retrieveThumbnail(cacheKey) != nullptr);
        QVERIFY(!cache->hasFailedThumbnail(cacheKey));
    }
}

void LoadingCacheTest::testCachedThumbnailSurvivesSourceRemoval()
{
    const QString source = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                             .path(QLatin1String("test.png"));

    if (!QFileInfo::exists(source))
    {
        QSKIP("Test data file not available; skipping cached-thumbnail test.");
    }

    QTemporaryDir dir;
    QVERIFY2(dir.isValid(), "Cannot create temporary directory");

    const QString path = dir.filePath(QLatin1String("test.png"));
    QVERIFY2(QFile::copy(source, path), "Cannot copy the test image");

    ThumbnailLoadThread thread;
    thread.setPixmapRequested(false);
    thread.setThumbnailSize(128);

    ThumbnailImageCatcher catcher(&thread);

    LoadingCache* const cache = LoadingCache::cache();
    {
        LoadingCache::CacheLock lock(cache);
        cache->removeThumbnails();
    }

    const ThumbnailIdentifier identifier(path);

    thread.find(identifier, 128);
    const QString cacheKey = thread.lastDescriptions().constLast().cacheKey();

    QCOMPARE(catcher.enqueue(), 1);
    QList<QImage> results  = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(!results.first().isNull());

    QVERIFY(QFile::remove(path));

    failedLoadWarnings = 0;

    thread.find(identifier, 128);
    QCOMPARE(catcher.enqueue(), 1);
    results = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(!results.first().isNull());

    qCDebug(DIGIKAM_TESTS_LOG) << "Failed load warnings after source removal:" << failedLoadWarnings;

    QCOMPARE(failedLoadWarnings, 0);

    {
        LoadingCache::CacheLock lock(cache);
        QVERIFY(!cache->hasFailedThumbnail(cacheKey));
    }
}

void LoadingCacheTest::testStorageOnlyLookupReturnsNullWithoutMarking()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("corrupt_jpeg_no_image.jpg"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping storage-only test.");
    }

    ThumbnailLoadThread thread;
    thread.setPixmapRequested(false);
    thread.setThumbnailSize(128);

    LoadingCache* const cache = LoadingCache::cache();
    {
        LoadingCache::CacheLock lock(cache);
        cache->removeThumbnails();
    }

    LoadingDescription storageOnly(path, PreviewSettings(), 128,
                                   LoadingDescription::NoColorConversion,
                                   LoadingDescription::PreviewParameters::Thumbnail);
    storageOnly.previewParameters.flags |= LoadingDescription::PreviewParameters::OnlyFromStorage;

    ThumbnailImageCatcher catcher(&thread);

    failedLoadWarnings = 0;
    markerHitLogs      = 0;

    QCOMPARE(catcher.enqueue(QList<LoadingDescription>{storageOnly}), 1);
    thread.load(storageOnly);
    const QList<QImage> results = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(results.first().isNull());
    QCOMPARE(failedLoadWarnings, 0);
    QCOMPARE(markerHitLogs, 0);

    {
        LoadingCache::CacheLock lock(cache);
        QVERIFY(!cache->hasFailedThumbnail(storageOnly.cacheKey()));
    }
}

void LoadingCacheTest::testFullRequestAfterStorageOnlyMarksTheFailure()
{
    const QString path = DTestDataDir::TestData(QString::fromUtf8("core/tests/fileio"))
                           .path(QLatin1String("corrupt_jpeg_no_image.jpg"));

    if (!QFileInfo::exists(path))
    {
        QSKIP("Test data file not available; skipping full-request test.");
    }

    ThumbnailLoadThread thread;
    thread.setPixmapRequested(false);
    thread.setThumbnailSize(128);

    LoadingCache* const cache = LoadingCache::cache();
    {
        LoadingCache::CacheLock lock(cache);
        cache->removeThumbnails();
    }

    LoadingDescription storageOnly(path, PreviewSettings(), 128,
                                   LoadingDescription::NoColorConversion,
                                   LoadingDescription::PreviewParameters::Thumbnail);
    storageOnly.previewParameters.flags |= LoadingDescription::PreviewParameters::OnlyFromStorage;

    LoadingDescription full(path, PreviewSettings(), 128,
                            LoadingDescription::NoColorConversion,
                            LoadingDescription::PreviewParameters::Thumbnail);

    QCOMPARE(full.cacheKey(), storageOnly.cacheKey());

    ThumbnailImageCatcher catcher(&thread);

    failedLoadWarnings = 0;
    markerHitLogs      = 0;

    QCOMPARE(catcher.enqueue(QList<LoadingDescription>{storageOnly}), 1);
    thread.load(storageOnly);
    QList<QImage> results = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(results.first().isNull());
    QCOMPARE(failedLoadWarnings, 0);
    QCOMPARE(markerHitLogs, 0);

    QCOMPARE(catcher.enqueue(QList<LoadingDescription>{full}), 1);
    thread.load(full);
    results = catcher.waitForThumbnails();

    QCOMPARE(results.size(), 1);
    QVERIFY(results.first().isNull());
    QCOMPARE(failedLoadWarnings, 1);
    QCOMPARE(markerHitLogs, 0);

    {
        LoadingCache::CacheLock lock(cache);
        QVERIFY(cache->hasFailedThumbnail(full.cacheKey()));
    }
}

#include "moc_loadingcache_utest.cpp"
