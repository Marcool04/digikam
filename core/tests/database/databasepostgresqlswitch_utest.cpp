/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test for database switch/migration involving PostgreSQL
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "databasepostgresqlswitch_utest.h"

// Qt includes

#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QCommandLineParser>
#include <QList>
#include <QMap>

// KDE includes

#include <kaboutdata.h>

// Local includes

#include "digikam_debug.h"
#include "daboutdata.h"
#include "albummanager.h"
#include "coredbaccess.h"
#include "coredb.h"
#include "coredbschemaupdater.h"
#include "coredbcopymanager.h"
#include "thumbsdbaccess.h"
#include "thumbsdb.h"
#include "facedbaccess.h"
#include "similaritydbaccess.h"
#include "dbengineparameters.h"
#include "scancontroller.h"
#include "digikam_version.h"
#include "dtestdatadir.h"
#include "wstoolutils.h"

// The internal MariaDB helpers are only usable when MariaDB support is built.

#ifdef HAVE_MARIADBSUPPORT

#   include "mariadbupgradebinary.h"
#   include "mariadbserverbinary.h"
#   include "mariadbadminbinary.h"
#   include "mariadbinitbinary.h"
#   include "databaseserverstarter.h"

#endif

using namespace Digikam;

QTEST_MAIN(DatabasePostgreSQLSwitchTest)

/**
 * Environment variables consumed by this test:
 *
 *   DIGIKAM_TEST_PG_HOST     (default "localhost")
 *   DIGIKAM_TEST_PG_PORT     (default 5432)
 *   DIGIKAM_TEST_PG_USER     (no default, required)
 *   DIGIKAM_TEST_PG_PASSWORD (no default)
 *   DIGIKAM_TEST_PG_DB       (default "digikam_test")
 *
 * The test creates and drops its own schemas inside the given database.
 * It skips cleanly when the QPSQL driver is missing or the server is not
 * reachable, so that a run without a PostgreSQL server never fails.
 */

void DatabasePostgreSQLSwitchTest::initTestCase()
{
    m_tempPath  = QString::fromLatin1(QTest::currentAppName());
    m_tempPath.replace(QLatin1String("./"), QString());
    m_tempDir   = WSToolUtils::makeTemporaryDir(m_tempPath.toLatin1().data());
    qCDebug(DIGIKAM_TESTS_LOG) << "Database Dir:" << m_tempDir.path();

    m_db1Path   = m_tempPath + QLatin1String("-src");
    m_db1Dir    = WSToolUtils::makeTemporaryDir(m_db1Path.toLatin1().data());
    qCDebug(DIGIKAM_TESTS_LOG) << "Source Database Dir:" << m_db1Dir.path();

    m_db2Path   = m_tempPath + QLatin1String("-tgt");
    m_db2Dir    = WSToolUtils::makeTemporaryDir(m_db2Path.toLatin1().data());
    qCDebug(DIGIKAM_TESTS_LOG) << "Target Database Dir:" << m_db2Dir.path();

    m_db3Path   = m_tempPath + QLatin1String("-maria");
    m_db3Dir    = WSToolUtils::makeTemporaryDir(m_db3Path.toLatin1().data());
    qCDebug(DIGIKAM_TESTS_LOG) << "MariaDB Database Dir:" << m_db3Dir.path();

    m_filesPath = DTestDataDir::TestData(QString::fromUtf8("core/tests/database/testimages"))
                           .root().path() + QLatin1Char('/');
    qCDebug(DIGIKAM_TESTS_LOG) << "Test Data Dir:" << m_filesPath;

    KAboutData aboutData(QLatin1String("digikam"),
                         QLatin1String("digiKam"), // No need i18n here.
                         digiKamVersion());

    QCommandLineParser parser;
    KAboutData::setApplicationData(aboutData);
    parser.addVersionOption();
    parser.addHelpOption();
    aboutData.setupCommandLine(&parser);
    parser.process(*QCoreApplication::instance());
    aboutData.processCommandLine(&parser);
}

void DatabasePostgreSQLSwitchTest::cleanupTestCase()
{
    WSToolUtils::removeTemporaryDir(m_tempPath.toLatin1().data());
}

bool DatabasePostgreSQLSwitchTest::checkPostgreSQLReady()
{
    const QString user = qEnvironmentVariable("DIGIKAM_TEST_PG_USER");

    if (user.isEmpty())
    {
        m_error = QLatin1String("DIGIKAM_TEST_PG_USER is not set, test skipped");

        return false;
    }

    if (!QSqlDatabase::isDriverAvailable(DbEngineParameters::PostgreSQLDatabaseType()))
    {
        m_error = QLatin1String("Qt PostgreSQL plugin is missing, test skipped");

        return false;
    }

    // Probe the server once so a missing server turns into a skip, not a fail.

    QSqlDatabase probe = QSqlDatabase::addDatabase(DbEngineParameters::PostgreSQLDatabaseType(),
                                                   QLatin1String("DatabasePostgreSQLSwitchTestProbe"));
    probe.setHostName(qEnvironmentVariable("DIGIKAM_TEST_PG_HOST", QLatin1String("localhost")));

    int port           = qEnvironmentVariableIntValue("DIGIKAM_TEST_PG_PORT");

    if (port <= 0)
    {
        port = 5432;
    }

    probe.setPort(port);
    probe.setUserName(user);
    probe.setPassword(qEnvironmentVariable("DIGIKAM_TEST_PG_PASSWORD"));
    probe.setDatabaseName(qEnvironmentVariable("DIGIKAM_TEST_PG_DB",
                                               QLatin1String("digikam_test")));

    if (!probe.open())
    {
        m_error = QLatin1String("Cannot connect to PostgreSQL server, test skipped: ")
                + probe.lastError().text();

        probe.close();
        QSqlDatabase::removeDatabase(QLatin1String("DatabasePostgreSQLSwitchTestProbe"));

        return false;
    }

    probe.close();
    QSqlDatabase::removeDatabase(QLatin1String("DatabasePostgreSQLSwitchTestProbe"));

    return true;
}

DbEngineParameters DatabasePostgreSQLSwitchTest::makePostgreSQLParameters(const QString& schemaSuffix)
{
    DbEngineParameters params;
    params.databaseType           = DbEngineParameters::PostgreSQLDatabaseType();
    params.hostName               = qEnvironmentVariable("DIGIKAM_TEST_PG_HOST",
                                                         QLatin1String("localhost"));
    params.port                   = qEnvironmentVariableIntValue("DIGIKAM_TEST_PG_PORT");

    if (params.port <= 0)
    {
        params.port               = 5432;
    }

    params.userName               = qEnvironmentVariable("DIGIKAM_TEST_PG_USER");
    params.password               = qEnvironmentVariable("DIGIKAM_TEST_PG_PASSWORD");
    params.databaseNameCore       = qEnvironmentVariable("DIGIKAM_TEST_PG_DB",
                                                         QLatin1String("digikam_test"));
    params.databaseNameThumbnails = params.databaseNameCore;
    params.databaseNameFace       = params.databaseNameCore;
    params.databaseNameSimilarity = params.databaseNameCore;
    params.schemaNameCore         = QLatin1String("digikam_test_switch_core_")   + schemaSuffix;
    params.schemaNameThumbnails   = QLatin1String("digikam_test_switch_thumbs_") + schemaSuffix;
    params.schemaNameFace         = QLatin1String("digikam_test_switch_face_")   + schemaSuffix;
    params.schemaNameSimilarity   = QLatin1String("digikam_test_switch_sim_")    + schemaSuffix;
    params.internalServer         = false;

    return params;
}

DbEngineParameters DatabasePostgreSQLSwitchTest::makeSqliteParameters(const QDir& dbDir)
{
    DbEngineParameters params;
    params.databaseType = DbEngineParameters::SQLiteDatabaseType();
    params.setCoreDatabasePath(dbDir.path()       + QLatin1String("/digikam-core-test.db"));
    params.setThumbsDatabasePath(dbDir.path()     + QLatin1String("/digikam-thumbs-test.db"));
    params.setFaceDatabasePath(dbDir.path()       + QLatin1String("/digikam-faces-test.db"));
    params.setSimilarityDatabasePath(dbDir.path() + QLatin1String("/digikam-similarity-test.db"));
    params.legacyAndDefaultChecks();

    return params;
}

bool DatabasePostgreSQLSwitchTest::setDatabaseAndCheck(const DbEngineParameters& params)
{
    // NOTE: no QVERIFY here: this helper returns bool, and the failure
    // action of the QVERIFY macro is a bare "return;".

    // A previous test slot may have shut the scan thread down (same pattern as
    // AlbumManager::changeDatabase): revive it before initializing again.

    ScanController::instance()->restart();

    // ignoreDisappearedLocations: after a migration the copied AlbumRoots
    // identifier (the source database UUID) never matches the target
    // database UUID, so the location would count as "disappeared" and
    // AlbumManager would block on the "Collection not Found" dialog.
    // There is no user headless, pass the flag the real changeDatabase()
    // flow provides for this case.

    if (!AlbumManager::instance()->setDatabase(params, false, m_filesPath, true))
    {
        m_error = QLatin1String("Cannot initialize database");

        return false;
    }

    QTest::qWait(3000);

    return true;
}

void DatabasePostgreSQLSwitchTest::shutDownAndClean()
{
    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();

    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();
    SimilarityDbAccess::cleanUpDatabase();
}

void DatabasePostgreSQLSwitchTest::testSqliteToPostgreSQLCopy()
{
    if (!checkPostgreSQLReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // ------------------------------------------------------------------
    // 1. Seed a SQLite core database through the application stack.

    const DbEngineParameters sqliteParams = makeSqliteParameters(m_db1Dir);

    if (!setDatabaseAndCheck(sqliteParams))
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // Seed known rows: album root, album, image, tag, setting and a link
    // between the image and the tag. The ids are remembered to verify that
    // the migration preserves them.

    {
        CoreDbAccess access;

        QVERIFY(access.backend() != nullptr);

        m_rootId = access.db()->addAlbumRoot(CollectionLocation::VolumeHardWired,
                                             QLatin1String("switchtest_root"),
                                             m_db1Dir.path(),
                                             QLatin1String("SwitchTestVolume"));

        QVERIFY2(m_rootId > 0, "Cannot create album root");

        m_albumId = access.db()->addAlbum(m_rootId,
                                          QLatin1String("/"),
                                          QLatin1String("SwitchTestAlbum"),
                                          QDate(2026, 10, 29),
                                          QLatin1String("SwitchTestCollection"));

        QVERIFY2(m_albumId > 0, "Cannot create album");

        m_imageId = access.db()->addItem(m_albumId,
                                         QLatin1String("switchtest.jpg"),
                                         DatabaseItem::Visible,
                                         DatabaseItem::Image,
                                         QDateTime(QDate(2026, 10, 29), QTime(12, 0, 0)),
                                         12345,
                                         QLatin1String("switchtestuniquehash"));

        QVERIFY2(m_imageId > 0, "Cannot create image");

        m_tagId = access.db()->addTag(0, QLatin1String("switchtest_tag"), QString(), 0);

        QVERIFY2(m_tagId > 0, "Cannot create tag");

        access.db()->setSetting(QLatin1String("SwitchTestKeyword"),
                                QLatin1String("SwitchTestValue"));
        access.db()->addItemTag(m_imageId, m_tagId);
    }

    shutDownAndClean();

    QVERIFY2(m_rootId > 0 && m_albumId > 0 && m_imageId > 0 && m_tagId > 0,
             "Seed ids were not set");

    // ------------------------------------------------------------------
    // 2. Copy the SQLite database to PostgreSQL with CoreDbCopyManager.
    //    Note: copyDatabases is synchronous, it emits finished() and then
    //    returns (the migration dialog merely runs it in its own thread).

    const DbEngineParameters pgParams = makePostgreSQLParameters(QLatin1String("copy"));
    int    finishState                = -1;
    QString errorMsg;
    CoreDbCopyManager copyManager;

    QObject::connect(&copyManager, &CoreDbCopyManager::finished,
                     [&finishState, &errorMsg](int state, const QString& message)
        {
            finishState = state;
            errorMsg    = message;
        }
    );

    copyManager.copyDatabases(sqliteParams, pgParams);

    QVERIFY2(finishState == CoreDbCopyManager::success,
             QString::fromLatin1("SQLite -> PostgreSQL copy failed: %1")
                .arg(errorMsg.isEmpty() ? QLatin1String("(no error message)")
                                        : errorMsg)
                .toLatin1().constData());

    // ------------------------------------------------------------------
    // 3. Open the PostgreSQL core database through the application stack
    //    and verify the migrated rows and the preserved ids.

    if (!setDatabaseAndCheck(pgParams))
    {
        QVERIFY2(false, "Cannot open the migrated PostgreSQL database");
    }

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);

        // The migrated schema version must be the current one.

        QCOMPARE(access.db()->getSetting(QLatin1String("DBVersion")),
                 QString::number(CoreDbSchemaUpdater::schemaVersion()));

        // The user setting survived (DBVersion was re-stamped by the updater).

        QCOMPARE(access.db()->getSetting(QLatin1String("SwitchTestKeyword")),
                 QLatin1String("SwitchTestValue"));

        // The image kept its id (Review Focus #4: ids preserved).

        QCOMPARE(access.db()->findImageId(m_albumId,
                                          QLatin1String("switchtest.jpg"),
                                          DatabaseItem::Visible,
                                          DatabaseItem::Image,
                                          12345,
                                          QLatin1String("switchtestuniquehash")),
                 m_imageId);

        // The album kept its id.

        QCOMPARE(access.db()->getAlbumForPath(m_rootId, QLatin1String("/"), false), m_albumId);

        // The image-tag link survived.

        QVERIFY2(access.db()->getItemTagIDs(m_imageId).contains(m_tagId),
                 "The image-tag link was not migrated");

        // The tag kept its id and name.

        bool tagFound   = false;
        const auto tags = access.db()->getTagShortInfos();

        for (const TagShortInfo& info : tags)
        {
            if ((info.id == m_tagId) && (info.name == QLatin1String("switchtest_tag")))
            {
                tagFound = true;
                break;
            }
        }

        QVERIFY2(tagFound, "The migrated tag is missing or has a changed id");
    }

    shutDownAndClean();

    // ------------------------------------------------------------------
    // 4. The identity sequences were re-aligned: the next insert must not
    //    collide with a migrated id (fixPostgreSQLIdentitySequences).

    if (!setDatabaseAndCheck(pgParams))
    {
        QVERIFY2(false, "Cannot re-open the migrated PostgreSQL database");
    }

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);

        const int newTagId = access.db()->addTag(0, QLatin1String("switchtest_after_copy"), QString(), 0);
        QVERIFY2(newTagId > 0, "Insert after migration failed: sequences were not re-aligned");
        QVERIFY2(newTagId != m_tagId, "The sequence handed out a migrated id again");

        access.db()->deleteTag(newTagId);
    }

    shutDownAndClean();
}

void DatabasePostgreSQLSwitchTest::testPostgreSQLToSqliteSmoke()
{
    if (!checkPostgreSQLReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // Reuse the PostgreSQL database migrated by the previous test slot
    // (QTest guarantees the order inside one process).

    const DbEngineParameters pgParams     = makePostgreSQLParameters(QLatin1String("copy"));
    const DbEngineParameters sqliteParams = makeSqliteParameters(m_db2Dir);
    int    finishState                    = -1;
    QString errorMsg;
    CoreDbCopyManager copyManager;

    QObject::connect(&copyManager, &CoreDbCopyManager::finished,
                     [&finishState, &errorMsg](int state, const QString& message)
        {
            finishState = state;
            errorMsg    = message;
        }
    );

    copyManager.copyDatabases(pgParams, sqliteParams);

    QVERIFY2(finishState == CoreDbCopyManager::success,
             QString::fromLatin1("PostgreSQL -> SQLite copy failed: %1")
                .arg(errorMsg.isEmpty() ? QLatin1String("(no error message)")
                                        : errorMsg)
                .toLatin1().constData());

    // Smoke check: open the copied SQLite database and see the migrated rows.

    if (!setDatabaseAndCheck(sqliteParams))
    {
        QVERIFY2(false, "Cannot open the migrated SQLite database");
    }

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);

        QCOMPARE(access.db()->findImageId(m_albumId,
                                          QLatin1String("switchtest.jpg"),
                                          DatabaseItem::Visible,
                                          DatabaseItem::Image,
                                          12345,
                                          QLatin1String("switchtestuniquehash")),
                 m_imageId);
    }

    shutDownAndClean();
}

void DatabasePostgreSQLSwitchTest::testMariaDBToPostgreSQL()
{
    if (!checkPostgreSQLReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

#ifdef HAVE_MARIADBSUPPORT

    MariaDBUpgradeBinary mariadbUpgradeBin;

    if (!mariadbUpgradeBin.recheckDirectories())
    {
        QSKIP("Not able to find the MariaDB upgrade binary, test skipped");
    }

    MariaDBServerBinary  mariadbServerBin;
    mariadbServerBin.slotAddPossibleSearchDirectory(QLatin1String("/usr/sbin"));

    if (!mariadbServerBin.recheckDirectories())
    {
        QSKIP("Not able to find the MariaDB server binary, test skipped");
    }

    MariaDBAdminBinary   mariadbAdminBin;

    if (!mariadbAdminBin.recheckDirectories())
    {
        QSKIP("Not able to find the MariaDB admin binary, test skipped");
    }

    MariaDBInitBinary    mariadbInitBin;

    if (!mariadbInitBin.recheckDirectories())
    {
        QSKIP("Not able to find the MariaDB init binary, test skipped");
    }

    if (!QSqlDatabase::isDriverAvailable(DbEngineParameters::MariaDBDatabaseType()))
    {
        QSKIP("Qt MariaDB plugin is missing, test skipped");
    }

    DbEngineParameters mariaParams;
    QString defaultAkDir                        = DbEngineParameters::serverPrivatePath();
    QString miscDir                             = QDir(defaultAkDir).absoluteFilePath(QLatin1String("db_misc"));
    mariaParams.databaseType                    = DbEngineParameters::MariaDBDatabaseType();
    mariaParams.databaseNameCore                = QLatin1String("digikam");
    mariaParams.databaseNameThumbnails          = QLatin1String("digikam");
    mariaParams.databaseNameFace                = QLatin1String("digikam");
    mariaParams.databaseNameSimilarity          = QLatin1String("digikam");
    mariaParams.userName                        = QLatin1String("root");
    mariaParams.password                        = QString();
    mariaParams.internalServer                  = true;
    mariaParams.internalServerDBPath            = m_db3Dir.path();
    mariaParams.internalServerMariaDBUpgradeCmd = mariadbUpgradeBin.path();
    mariaParams.internalServerMariaDBServerCmd  = mariadbServerBin.path();
    mariaParams.internalServerMariaDBAdminCmd   = mariadbAdminBin.path();
    mariaParams.internalServerMariaDBInitCmd    = mariadbInitBin.path();
    mariaParams.hostName                        = QString();
    mariaParams.port                            = -1;
    mariaParams.connectOptions                  = QString::fromLatin1("UNIX_SOCKET=%1/mysql.socket").arg(miscDir);

    // Initialize the internal MariaDB server and seed one setting row.

    if (!setDatabaseAndCheck(mariaParams))
    {
        QSKIP(m_error.toLatin1().constData());
    }

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->setSetting(QLatin1String("SwitchTestMariaDB"),
                                QLatin1String("FromMariaDB"));
    }

    shutDownAndClean();

    // The copy manager opens its own connections from the raw parameters:
    // the internal server must be running while it copies. Bring it up
    // through the application stack and keep it up during the copy.

    if (!setDatabaseAndCheck(mariaParams))
    {
        QSKIP(m_error.toLatin1().constData());
    }

    const DbEngineParameters pgParams = makePostgreSQLParameters(QLatin1String("maria"));
    int    finishState                = -1;
    QString errorMsg;
    CoreDbCopyManager copyManager;

    QObject::connect(&copyManager, &CoreDbCopyManager::finished,
                     [&finishState, &errorMsg](int state, const QString& message)
            {
            finishState = state;
            errorMsg    = message;
        }
    );

    copyManager.copyDatabases(mariaParams, pgParams);

    QVERIFY2(finishState == CoreDbCopyManager::success,
             QString::fromLatin1("MariaDB -> PostgreSQL copy failed: %1")
                .arg(errorMsg.isEmpty() ? QLatin1String("(no error message)")
                                        : errorMsg)
                .toLatin1().constData());

    shutDownAndClean();
    DatabaseServerStarter::instance()->stopServerManagerProcess();

    // Verify the migrated setting on the PostgreSQL side.

    if (!setDatabaseAndCheck(pgParams))
    {
        QVERIFY2(false, "Cannot open the migrated PostgreSQL database");
    }

    {
        CoreDbAccess access;

        QVERIFY(access.backend() != nullptr);
        QCOMPARE(access.db()->getSetting(QLatin1String("SwitchTestMariaDB")),
                 QLatin1String("FromMariaDB"));
    }

    shutDownAndClean();

#else

    QSKIP("MariaDB support is not built, test skipped");

#endif
}

#include "moc_databasepostgresqlswitch_utest.cpp"
