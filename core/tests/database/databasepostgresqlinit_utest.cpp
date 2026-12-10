/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : unit test program for digiKam PostgreSQL database init
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "databasepostgresqlinit_utest.h"

// Qt includes

#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTimer>
#include <QCommandLineParser>
#include <QRegularExpression>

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
#include "thumbsdbbackend.h"
#include "facedbaccess.h"
#include "similaritydbaccess.h"
#include "dbengineparameters.h"
#include "scancontroller.h"
#include "digikam_version.h"
#include "dtestdatadir.h"
#include "wstoolutils.h"

using namespace Digikam;

QTEST_MAIN(DatabasePostgreSQLInitTest)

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

void DatabasePostgreSQLInitTest::initTestCase()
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

void DatabasePostgreSQLInitTest::cleanupTestCase()
{
    WSToolUtils::removeTemporaryDir(m_tempPath.toLatin1().data());
}

bool DatabasePostgreSQLInitTest::connectAndCheckReady()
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
    params.schemaNameCore         = QLatin1String("digikam_test_core");
    params.schemaNameThumbnails   = QLatin1String("digikam_test_thumbs");
    params.schemaNameFace         = QLatin1String("digikam_test_face");
    params.schemaNameSimilarity   = QLatin1String("digikam_test_similarity");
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
                                                       QLatin1String("DatabasePostgreSQLInitTestProbe"));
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

    QSqlDatabase::removeDatabase(QLatin1String("DatabasePostgreSQLInitTestProbe"));

    // ------------------------------------------------------------------------------------
    // Full init through the application stack: this exercises the search_path setup,
    // the privilege checks, CreateDB / CreateIndices / CreateTriggers and the schema
    // version of all four logical databases.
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

void DatabasePostgreSQLInitTest::shutDownAndClean()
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

void DatabasePostgreSQLInitTest::testPostgreSQLInit()
{
    if (!connectAndCheckReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // The schema updater must have stamped the current core schema version.
    // NOTE: keep the CoreDbAccess instance scoped: shutDownAndClean() below
    // frees the static private, and the destructor must not run after that.

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        QCOMPARE(access.db()->getSetting(QLatin1String("DBVersion")),
                 QString::number(CoreDbSchemaUpdater::schemaVersion()));

        // The root tag inserted by CreateTriggers must exist.

        bool rootTagFound = false;
        const auto tags   = access.db()->getTagShortInfos();

        for (const TagShortInfo& info : tags)
        {
            if (info.id == 0)
            {
                rootTagFound = true;
                break;
            }
        }

        QVERIFY2(rootTagFound, "The _Digikam_root_tag_ (id 0) is missing after init");
    }

    shutDownAndClean();
}

void DatabasePostgreSQLInitTest::testSchemaIsolation()
{
    // NOTE: this test relies on the connection opened by testPostgreSQLInit,
    // run in the same process. Order is guaranteed by QTest.

    if (!connectAndCheckReady())
    {
        QSKIP(m_error.toLatin1().constData());
    }

    // Write a setting through the core connection (schema digikam_test_core)...

    {
        CoreDbAccess access;
        QVERIFY(access.backend() != nullptr);
        access.db()->setSetting(QLatin1String("IsolationTestKeyword"),
                                QLatin1String("core"));
    }

    // ...and check that the thumbnails connection, pointed to the same physical
    // database but to the schema digikam_test_thumbs, cannot see it.

    {
        ThumbsDbAccess access;
        QVERIFY(access.backend() != nullptr);

        QMap<QString, QVariant> bindingMap;
        bindingMap.insert(QLatin1String(":keyword"), QLatin1String("IsolationTestKeyword"));

        QVariantList values;
        QCOMPARE(access.backend()->execDBAction(QLatin1String("SelectThumbnailSetting"),
                                                bindingMap, &values),
                 BdEngineBackend::NoErrors);

        QVERIFY2(values.isEmpty(),
                 "The thumbs schema sees a core Settings row: search_path isolation is broken");
    }

    shutDownAndClean();
}

#include "moc_databasepostgresqlinit_utest.cpp"
