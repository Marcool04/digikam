/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-22
 * Description : unit test for the counted transaction begin/commit/rollback pairing
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbtransaction_utest.h"

// Qt includes

#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTest>

// Local includes

#include "digikam_debug.h"
#include "dbenginebackend.h"
#include "dbengineparameters.h"
#include "thumbsdbaccess.h"
#include "thumbsdbbackend.h"

using namespace Digikam;

QTEST_MAIN(DBTransactionTest)

namespace
{

// The table the tests write to. Created once per test on the thumbs backend.

bool createTestTable(BdEngineBackend* const be)
{
    return (be->execSql(QLatin1String("CREATE TABLE IF NOT EXISTS trx_test (v INTEGER)")) ==
            BdEngineBackend::NoErrors) &&
           (be->execSql(QLatin1String("DELETE FROM trx_test")) == BdEngineBackend::NoErrors);
}

// @todo: exercise a failing rollback()/commit() and the hasLocalData() clamp
// branch (call from a thread with no thread-local data); review-covered only.

} // namespace

void DBTransactionTest::initTestCase()
{
    // Default: a throwaway SQLite database, runs everywhere. To run against a
    // MariaDB server instead, set DIGIKAM_TEST_MYSQL_DSN=host:port:user:password
    // (database "digikam_test_dbtransaction" must exist; throwaway server only):
    //
    //   DIGIKAM_TEST_MYSQL_DSN=127.0.0.1:3306:root:secret ./digikam-dbtransaction_utest

    const QString dsn = QString::fromLocal8Bit(qgetenv("DIGIKAM_TEST_MYSQL_DSN"));

    DbEngineParameters params;

    if (!dsn.isEmpty())
    {
        const QStringList parts = dsn.split(QLatin1Char(':'));

        QVERIFY2(parts.size() == 4,
                 "DIGIKAM_TEST_MYSQL_DSN must be host:port:user:password");

        bool      portOk = false;
        const int port   = parts.at(1).toInt(&portOk);

        QVERIFY2(portOk && (port > 0) && (port <= 65535),
                 "DIGIKAM_TEST_MYSQL_DSN port must be in 1..65535");

        if (!QSqlDatabase::isDriverAvailable(DbEngineParameters::MariaDBDatabaseType()))
        {
            QSKIP("Qt MariaDB plugin is missing");
        }

        params.databaseType           = DbEngineParameters::MariaDBDatabaseType();
        params.databaseNameCore       = QLatin1String("digikam_test_dbtransaction");
        params.databaseNameThumbnails = QLatin1String("digikam_test_dbtransaction");
        params.databaseNameFace       = QLatin1String("digikam_test_dbtransaction");
        params.databaseNameSimilarity = QLatin1String("digikam_test_dbtransaction");
        params.hostName               = parts.at(0);
        params.port                   = port;
        params.userName               = parts.at(2);
        params.password               = parts.at(3);
        params.internalServer         = false;

        ThumbsDbAccess::setParameters(params);
        QVERIFY2(ThumbsDbAccess::checkReadyForUse(nullptr),
                 "Cannot reach the server named by DIGIKAM_TEST_MYSQL_DSN");
    }
    else
    {
        if (!QSqlDatabase::isDriverAvailable(DbEngineParameters::SQLiteDatabaseType()))
        {
            QSKIP("Qt SQLite plugin is missing");
        }

        params.databaseType = DbEngineParameters::SQLiteDatabaseType();
        params.setCoreDatabasePath(m_tempDir.filePath(QLatin1String("digikam-core-test.db")));
        params.setThumbsDatabasePath(m_tempDir.filePath(QLatin1String("digikam-thumbs-test.db")));
        params.setFaceDatabasePath(m_tempDir.filePath(QLatin1String("digikam-faces-test.db")));
        params.setSimilarityDatabasePath(m_tempDir.filePath(QLatin1String("digikam-similarity-test.db")));
        params.legacyAndDefaultChecks();

        ThumbsDbAccess::setParameters(params);
    }
}

void DBTransactionTest::cleanupTestCase()
{
    // cleanupTestCase also runs when initTestCase failed before setParameters.

    if (ThumbsDbAccess::isInitialized())
    {
        // Leave no test table behind on a server backend.

        {
            ThumbsDbAccess access;
            access.backend()->execSql(QLatin1String("DROP TABLE IF EXISTS trx_test"));
        }

        ThumbsDbAccess::cleanUpDatabase();
    }
}

bool DBTransactionTest::queryRowCount(int& count)
{
    ThumbsDbAccess access;
    QSqlQuery      query = access.backend()->execQuery(QLatin1String("SELECT COUNT(*) FROM trx_test"));

    if (!query.next())
    {
        return false;
    }

    count = query.value(0).toInt();

    return true;
}

void DBTransactionTest::testCommitPersists()
{
    ThumbsDbAccess    access;
    BdEngineBackend* const be = access.backend();

    QVERIFY(createTestTable(be));

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->isInTransaction());
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (1)")) == BdEngineBackend::NoErrors);
    QVERIFY(be->commitTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(!be->isInTransaction());

    int count = -1;
    QVERIFY(queryRowCount(count));
    QCOMPARE(count, 1);
}

void DBTransactionTest::testRollbackDiscardsAndBalancesCounter()
{
    ThumbsDbAccess    access;
    BdEngineBackend* const be = access.backend();

    QVERIFY(createTestTable(be));

    // A rollback must both discard the write and balance the counted level,
    // so the next begin opens a real transaction again.

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (1)")) == BdEngineBackend::NoErrors);
    be->rollbackTransaction();
    QVERIFY(!be->isInTransaction());

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (2)")) == BdEngineBackend::NoErrors);
    be->rollbackTransaction();

    int count = -1;
    QVERIFY(queryRowCount(count));
    QCOMPARE(count, 0);
}

void DBTransactionTest::testUnpairedRollbackThenBeginStillTransactions()
{
    ThumbsDbAccess    access;
    BdEngineBackend* const be = access.backend();

    QVERIFY(createTestTable(be));

    // Unpaired rollback must not disturb the counter: the following begin
    // has to open a real transaction, so its rollback discards the write.

    be->rollbackTransaction();

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (1)")) == BdEngineBackend::NoErrors);
    be->rollbackTransaction();

    int count = -1;
    QVERIFY(queryRowCount(count));
    QCOMPARE(count, 0);
}

void DBTransactionTest::testUnpairedCommitThenBeginStillTransactions()
{
    ThumbsDbAccess    access;
    BdEngineBackend* const be = access.backend();

    QVERIFY(createTestTable(be));

    // Unpaired commit must not drive the counter below zero: the following
    // begin has to open a real transaction, so its rollback discards the write.

    QVERIFY(be->commitTransaction() == BdEngineBackend::NoErrors);

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (1)")) == BdEngineBackend::NoErrors);
    be->rollbackTransaction();

    int count = -1;
    QVERIFY(queryRowCount(count));
    QCOMPARE(count, 0);
}

void DBTransactionTest::testNestedTransactions()
{
    ThumbsDbAccess    access;
    BdEngineBackend* const be = access.backend();

    QVERIFY(createTestTable(be));

    // Inner rollback only balances the count; the real commit happens at
    // the outermost level.

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    be->rollbackTransaction();
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (1)")) == BdEngineBackend::NoErrors);
    QVERIFY(be->commitTransaction() == BdEngineBackend::NoErrors);

    int count = -1;
    QVERIFY(queryRowCount(count));
    QCOMPARE(count, 1);

    // Inner commit only balances the count; the real rollback happens at
    // the outermost level.

    QVERIFY(be->execSql(QLatin1String("DELETE FROM trx_test")) == BdEngineBackend::NoErrors);

    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->beginTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->commitTransaction() == BdEngineBackend::NoErrors);
    QVERIFY(be->execSql(QLatin1String("INSERT INTO trx_test (v) VALUES (2)")) == BdEngineBackend::NoErrors);
    be->rollbackTransaction();

    QVERIFY(queryRowCount(count));
    QCOMPARE(count, 0);
}
