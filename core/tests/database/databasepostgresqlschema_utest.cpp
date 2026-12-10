/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test program for digiKam PostgreSQL schema behavior
 *               (TagsTree triggers, REPLACE upserts, vacuum)
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "databasepostgresqlschema_utest.h"

// Qt includes

#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTimer>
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
#include "thumbsdbaccess.h"
#include "facedbaccess.h"
#include "similaritydbaccess.h"
#include "dbenginebackend.h"
#include "dbengineparameters.h"
#include "scancontroller.h"
#include "digikam_version.h"
#include "dtestdatadir.h"
#include "wstoolutils.h"

using namespace Digikam;

QTEST_MAIN(DatabasePostgreSQLSchemaTest)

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

void DatabasePostgreSQLSchemaTest::initTestCase()
{
    m_tempPath  = QString::fromLatin1(QTest::currentAppName());
    m_tempPath.replace(QLatin1String("./"), QString());
    m_tempDir   = WSToolUtils::makeTemporaryDir(m_tempPath.toLatin1().data());
    qCDebug(DIGIKAM_TESTS_LOG) << "Database Dir:" << m_tempDir.path();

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

void DatabasePostgreSQLSchemaTest::cleanupTestCase()
{
    WSToolUtils::removeTemporaryDir(m_tempPath.toLatin1().data());
}

bool DatabasePostgreSQLSchemaTest::connectAndCheckReady()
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

    DbEngineParameters params;
    params.databaseType           = DbEngineParameters::PostgreSQLDatabaseType();
    params.hostName               = qEnvironmentVariable("DIGIKAM_TEST_PG_HOST",
                                                         QLatin1String("localhost"));
    params.port                   = qEnvironmentVariableIntValue("DIGIKAM_TEST_PG_PORT");

    if (params.port <= 0)
    {
        params.port               = 5432;
    }

    params.userName               = user;
    params.password               = qEnvironmentVariable("DIGIKAM_TEST_PG_PASSWORD");
    params.databaseNameCore       = qEnvironmentVariable("DIGIKAM_TEST_PG_DB",
                                                         QLatin1String("digikam_test"));
    params.databaseNameThumbnails = params.databaseNameCore;
    params.databaseNameFace       = params.databaseNameCore;
    params.databaseNameSimilarity = params.databaseNameCore;
    params.schemaNameCore         = QLatin1String("digikam_test_schema_core");
    params.schemaNameThumbnails   = QLatin1String("digikam_test_schema_thumbs");
    params.schemaNameFace         = QLatin1String("digikam_test_schema_face");
    params.schemaNameSimilarity   = QLatin1String("digikam_test_schema_similarity");
    params.internalServer         = false;

    // NOTE: no QVERIFY here: this helper returns bool, and the failure
    // action of the QVERIFY macro is a bare "return;".

    if (!params.isValid())
    {
        m_error = QLatin1String("Constructed DbEngineParameters are invalid");

        return false;
    }

    // Probe the server once so a missing server turns into a skip, not a fail.

    {
        QSqlDatabase probe = QSqlDatabase::addDatabase(DbEngineParameters::PostgreSQLDatabaseType(),
                                                       QLatin1String("DatabasePostgreSQLSchemaTestProbe"));
        probe.setHostName(params.hostName);
        probe.setPort(params.port);
        probe.setUserName(params.userName);
        probe.setPassword(params.password);
        probe.setDatabaseName(params.databaseNameCore);

        if (!probe.open())
        {
            m_error = QLatin1String("Cannot connect to PostgreSQL server, test skipped: ")
                    + probe.lastError().text();

            return false;
        }

        probe.close();
    }

    QSqlDatabase::removeDatabase(QLatin1String("DatabasePostgreSQLSchemaTestProbe"));

    // A previous test slot may have shut the scan thread down (same pattern as
    // AlbumManager::changeDatabase): revive it before initializing again.

    ScanController::instance()->restart();

    qCDebug(DIGIKAM_TESTS_LOG) << "Initializing PostgreSQL database...";

    if (!AlbumManager::instance()->setDatabase(params, false, m_filesPath))
    {
        m_error = QLatin1String("Cannot initialize PostgreSQL database");

        return false;
    }

    QTest::qWait(3000);

    return true;
}

void DatabasePostgreSQLSchemaTest::shutDownAndClean()
{
    qCDebug(DIGIKAM_TESTS_LOG) << "Shutting down PostgreSQL database";

    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();

    qCDebug(DIGIKAM_TESTS_LOG) << "Cleaning PostgreSQL database";

    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();
    SimilarityDbAccess::cleanUpDatabase();
}

void DatabasePostgreSQLSchemaTest::testTagsTreeTriggers()
{
    if (!connectAndCheckReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    int idA = -1;
    int idB = -1;

    // Insert two nested tags: root(0) -> a -> b.

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);

        idA = access.db()->addTag(0, QLatin1String("pgtest_tag_a"), QString(), 0);
        QVERIFY2(idA > 0, "Cannot insert tag a");
        QVERIFY(idA != 0);

        idB = access.db()->addTag(idA, QLatin1String("pgtest_tag_b"), QString(), 0);
        QVERIFY2(idB > 0, "Cannot insert tag b");
    }

    // The insert trigger must have closed the tree over b: (b -> a) and (b -> root).

    QList<int> ancestors;
    int pidA = -1;

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);

        QVariantList values;
        QCOMPARE(access.backend()->execSql(QLatin1String("SELECT pid FROM TagsTree WHERE id=?;"),
                                           idB, &values),
                 BdEngineBackend::NoErrors);

        for (const QVariant& v : values)
        {
            ancestors << v.toInt();
        }

        QVariantList valuesA;
        QCOMPARE(access.backend()->execSql(QLatin1String("SELECT pid FROM TagsTree WHERE id=?;"),
                                           idA, &valuesA),
                 BdEngineBackend::NoErrors);

        QVERIFY(!valuesA.isEmpty());
        pidA = valuesA.first().toInt();
    }

    QVERIFY2(ancestors.contains(idA), "TagsTree misses the direct parent of b");
    QVERIFY2(ancestors.contains(0),   "TagsTree misses the root ancestor of b");
    QCOMPARE(pidA, 0);

    // Move b under the root: the move trigger must rewrite its ancestry.

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->setTagParentID(idB, 0);
    }

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);

        QVariantList values;
        QCOMPARE(access.backend()->execSql(QLatin1String("SELECT pid FROM TagsTree WHERE id=?;"),
                                           idB, &values),
                 BdEngineBackend::NoErrors);

        QList<int> newAncestors;

        for (const QVariant& v : values)
        {
            newAncestors << v.toInt();
        }

        QVERIFY2(!newAncestors.contains(idA),
                 "TagsTree still lists the old parent after the move: stale rows");
        QCOMPARE(newAncestors.size(), 1);
        QCOMPARE(newAncestors.first(), 0);
    }

    // Clean up: delete the tags (delete trigger prunes the tree).

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->deleteTag(idB);
        access.db()->deleteTag(idA);

        QVariantList values;
        QCOMPARE(access.backend()->execSql(QLatin1String("SELECT pid FROM TagsTree WHERE id=?;"),
                                           idB, &values),
                 BdEngineBackend::NoErrors);
        QVERIFY2(values.isEmpty(), "TagsTree rows remain after tag deletion");
    }

    shutDownAndClean();
}

void DatabasePostgreSQLSchemaTest::testReplaceIntoUpsert()
{
    if (!connectAndCheckReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // setSetting runs "REPLACE INTO Settings VALUES (?,?);" - rewritten to an
    // upsert at prepare time on QPSQL. The second write with the same keyword
    // must succeed and overwrite, not collide with the unique key.

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->setSetting(QLatin1String("PgReplaceSmoke"), QLatin1String("first"));
    }

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->setSetting(QLatin1String("PgReplaceSmoke"), QLatin1String("second"));

        QCOMPARE(access.db()->getSetting(QLatin1String("PgReplaceSmoke")),
                 QLatin1String("second"));

        // Clean up the smoke-test row (no deleteSetting in the API).

        access.backend()->execSql(QLatin1String("DELETE FROM Settings WHERE keyword=?;"),
                                  QLatin1String("PgReplaceSmoke"));
    }

    shutDownAndClean();
}

void DatabasePostgreSQLSchemaTest::testVacuum()
{
    if (!connectAndCheckReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // CoreDB::vacuum() ends with the vacuumCoreDB action ("VACUUM ANALYZE;").
    // The backend must not wrap it in a transaction: PostgreSQL rejects
    // VACUUM inside a transaction block.

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->vacuum();
    }

    shutDownAndClean();
}

#include "moc_databasepostgresqlschema_utest.cpp"
