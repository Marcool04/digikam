/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-03
 * Description : unit test for DB job threads around database teardown
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbjobs_utest.h"

// Qt includes

#include <QApplication>
#include <QDir>
#include <QSignalSpy>
#include <QTest>

// Local includes

#include "digikam_debug.h"
#include "albummanager.h"
#include "coredbaccess.h"
#include "thumbsdbaccess.h"
#include "facedbaccess.h"
#include "similaritydbaccess.h"
#include "dbengineparameters.h"
#include "dbjobsmanager.h"
#include "dbjobinfo.h"
#include "dbjobsthread.h"
#include "scancontroller.h"

using namespace Digikam;

QTEST_MAIN(DBJobsTest)

void DBJobsTest::initTestCase()
{
    qCDebug(DIGIKAM_TESTS_LOG) << "Database Dir:" << m_tempDir.path();
}

void DBJobsTest::cleanupTestCase()
{
    ScanController::instance()->shutDown();
}

void DBJobsTest::initDatabase()
{
    const QString albumRoot = m_tempDir.filePath(QLatin1String("collection"));
    QVERIFY(QDir().mkpath(albumRoot));

    DbEngineParameters params;
    params.databaseType     = DbEngineParameters::SQLiteDatabaseType();
    params.setCoreDatabasePath(m_tempDir.filePath(QLatin1String("digikam-core-test.db")));
    params.setThumbsDatabasePath(m_tempDir.filePath(QLatin1String("digikam-thumbs-test.db")));
    params.setFaceDatabasePath(m_tempDir.filePath(QLatin1String("digikam-faces-test.db")));
    params.setSimilarityDatabasePath(m_tempDir.filePath(QLatin1String("digikam-similarity-test.db")));
    params.legacyAndDefaultChecks();

    QVERIFY2(AlbumManager::instance()->setDatabase(params, false, albumRoot),
             "Cannot initialize Sqlite database");
}

void DBJobsTest::shutDownDatabase()
{
    // No ScanController::shutDown() here: the tests re-initialize with
    // AlbumManager::setDatabase(), which hangs on a shut-down controller.

    AlbumManager::instance()->cleanUp();
    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();
    SimilarityDbAccess::cleanUpDatabase();
}

void DBJobsTest::testTeardownEndsIdleJobThread()
{
    initDatabase();

    TagsDBJobInfo jInfo;
    jInfo.setFaceFoldersJob();

    TagsDBJobsThread* const thread = DBJobsManager::instance()->startTagsJobThread(jInfo);
    QVERIFY(thread != nullptr);

    QSignalSpy spy(thread, SIGNAL(signalFinished()));
    QVERIFY(spy.wait(10000));

    shutDownDatabase();

    QVERIFY(thread->isFinished());
}

void DBJobsTest::testGuardRefusesJobThreadsAfterTeardown()
{
    initDatabase();
    shutDownDatabase();

    QVERIFY(CoreDbAccess::databaseWatch()                                                      == nullptr);

    QVERIFY(DBJobsManager::instance()->startTagsJobThread(TagsDBJobInfo())                     == nullptr);
    QVERIFY(DBJobsManager::instance()->startAlbumsJobThread(AlbumsDBJobInfo())                 == nullptr);
    QVERIFY(DBJobsManager::instance()->startDatesJobThread(DatesDBJobInfo())                   == nullptr);
    QVERIFY(DBJobsManager::instance()->startGPSJobThread(GPSDBJobInfo())                       == nullptr);
    QVERIFY(DBJobsManager::instance()->startSearchesJobThread(SearchesDBJobInfo(QList<int>())) == nullptr);

    // A setParameters() call that leaves the back-end unrecreated (identical
    // parameters on a freshly created priv) must not re-arm the guard.

    CoreDbAccess::setParameters(DbEngineParameters());

    QVERIFY(DBJobsManager::instance()->startTagsJobThread(TagsDBJobInfo()) == nullptr);
}

void DBJobsTest::testRearmAcceptsJobThreads()
{
    initDatabase();
    shutDownDatabase();

    initDatabase();

    TagsDBJobInfo jInfo;
    jInfo.setFaceFoldersJob();

    TagsDBJobsThread* const thread = DBJobsManager::instance()->startTagsJobThread(jInfo);
    QVERIFY(thread != nullptr);

    QSignalSpy spy(thread, SIGNAL(signalFinished()));
    QVERIFY(spy.wait(10000));

    shutDownDatabase();

    QVERIFY(thread->isFinished());
}

#include "moc_dbjobs_utest.cpp"
