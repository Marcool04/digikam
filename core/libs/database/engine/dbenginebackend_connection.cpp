/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-04-15
 * Description : Database engine abstract database backend
 *
 * SPDX-FileCopyrightText: 2007-2012 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbenginebackend_p.h"

// C++ includes

#include <iterator>

// Qt includes

#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlDriver>
#include <QSqlError>
#include <QSqlRecord>
#include <QThread>
#include <QTime>

// Local includes

#include "digikam_debug.h"
#include "digikam_globals.h"
#include "dbengineactiontype.h"
#include "dbenginesqlrewrite.h"

namespace Digikam
{

// -----------------------------------------------------------------------------------------

DbEngineThreadData::~DbEngineThreadData()
{
    if (transactionCount)
    {
        qCDebug(DIGIKAM_DBENGINE_LOG) << "WARNING !!! Transaction count is"
                                      << transactionCount << "when destroying database!!!";
    }

    closeDatabase();
}

void DbEngineThreadData::closeDatabase()
{
    if (!connectionName.isNull())
    {
        {
            QSqlDatabase database = QSqlDatabase::database(connectionName, false);

            if (database.isOpen())
            {
                database.close();
            }
        }

        // Remove connection

        QSqlDatabase::removeDatabase(connectionName);
    }

    // clear variables

    valid            = 0;
    transactionCount = 0;
    connectionName   = QString();
    lastError        = QSqlError();
}

BdEngineBackendPrivate::BdEngineBackendPrivate(BdEngineBackend* const backend)
    : q(backend)
{
}

BdEngineBackendPrivate::~BdEngineBackendPrivate()
{
    // Must be shut down from the main thread.
    // Clean up the QThreadStorage. It deletes any stored data.

    threadDataStorage.setLocalData(nullptr);
}

void BdEngineBackendPrivate::init(const QString& name, DbEngineLocking* const l)
{
    backendName = name;
    lock        = l;

    qRegisterMetaType<DbEngineErrorAnswer*>("DbEngineErrorAnswer*");
    qRegisterMetaType<QSqlError>();
}

/**
 * "A connection can only be used from within the thread that created it.
 *  Moving connections between threads or creating queries from a different thread is not supported."
 * => one QSqlDatabase object per thread.
 * The main class' open/close methods only interact with the "firstDatabase" object.
 * When another thread requests a DB, a new connection is opened and closed at
 * finishing of the thread.
 */
QSqlDatabase BdEngineBackendPrivate::databaseForThread()
{
    DbEngineThreadData* threadData = nullptr;

    if (!threadDataStorage.hasLocalData())
    {
        threadData = new DbEngineThreadData;
        threadDataStorage.setLocalData(threadData);
    }
    else
    {
        threadData = threadDataStorage.localData();
    }

    // do we need to reopen the database because parameter changed and validity was increased?

    if (threadData->valid && (threadData->valid < currentValidity))
    {
        threadData->closeDatabase();
    }

    QSqlDatabase database;

    if (!threadData->connectionName.isNull())
    {
       database = QSqlDatabase::database(threadData->connectionName, false);
    }

    if (!threadData->valid || !database.isOpen())
    {
        database                   = createDatabaseConnection();
        threadData->connectionName = database.connectionName();

        if (database.open())
        {
            if (parameters.isPostgreSQL())
            {
                initPostgreSQLSession(database);
            }

            threadData->valid = currentValidity;
        }
        else
        {
            qCDebug(DIGIKAM_DBENGINE_LOG) << "Error while opening the database. Error was"
                                          << database.lastError();
        }
    }

    return database;
}

void BdEngineBackendPrivate::initPostgreSQLSession(QSqlDatabase& database)
{
    // Per-connection session setup for PostgreSQL, run on every thread-local
    // open: create the schema of the logical database if needed and route
    // unqualified table names to it.

    const QString schema = parameters.schemaNameCore.isEmpty()
        ? QLatin1String("public")
        : parameters.schemaNameCore;

    // Quote the identifier and double any embedded quote character.

    const QString quoted = QLatin1Char('"')
                         + QString(schema).replace(QLatin1Char('"'), QLatin1String("\"\""))
                         + QLatin1Char('"');

    QSqlQuery query(database);

    if (!query.exec(QString::fromLatin1("CREATE SCHEMA IF NOT EXISTS %1").arg(quoted)))
    {
        qCWarning(DIGIKAM_DBENGINE_LOG) << "PostgreSQL: failed to create schema" << schema
                                        << ":" << query.lastError().text();
    }

    if (!query.exec(QString::fromLatin1("SET search_path TO %1, public").arg(quoted)))
    {
        qCWarning(DIGIKAM_DBENGINE_LOG) << "PostgreSQL: failed to set search_path to schema" << schema
                                        << ":" << query.lastError().text();
    }

    // The citext extension provides the case-insensitive tag names matching
    // the MariaDB/SQLite behavior. CREATE EXTENSION is idempotent (IF NOT
    // EXISTS) and needs only the CREATE privilege on the database, which the
    // setup already requires (citext is a trusted extension since
    // PostgreSQL 13; on older servers a DBA must run "CREATE EXTENSION
    // citext;" once, and a failure here only warns: schema creation on a
    // CITEXT column then fails with a clear error). Only meaningful for
    // the core schema: the other logical databases have no
    // case-insensitive name columns.

    if (!query.exec(QLatin1String("CREATE EXTENSION IF NOT EXISTS citext")))
    {
        qCWarning(DIGIKAM_DBENGINE_LOG) << "PostgreSQL: failed to create citext extension:"
                                        << query.lastError().text();
    }

    // Optional version probe: warn only, the server may still work.
    // PostgreSQL 13 is the practical floor: citext became a trusted
    // extension there, so the digiKam role can create it without a DBA.
    // The schema syntax itself goes back to 10; tested against 13 and 18.

    if (query.exec(QString::fromLatin1("SHOW server_version_num")) && query.next())
    {
        bool ok          = false;
        const int verNum = query.value(0).toString().toInt(&ok);

        if (ok && (verNum < 130000))
        {
            qCWarning(DIGIKAM_DBENGINE_LOG) << "PostgreSQL server version" << verNum
                                            << "is too old, PostgreSQL 13+ is required";
        }
    }
}

QSqlDatabase BdEngineBackendPrivate::createDatabaseConnection()
{
    QSqlDatabase database  = QSqlDatabase::addDatabase(parameters.databaseType, connectionName());
    QString connectOptions = parameters.connectOptions;

    if (parameters.isSQLite())
    {
        QStringList toAdd;
/*
        if (!parameters.walMode)
        {
            // Enable shared cache, especially useful
            // with SQLite >= 3.5.0 and WAL mode is disabled.

            toAdd << QLatin1String("QSQLITE_ENABLE_SHARED_CACHE");
        }
*/
        // We do our own waiting.

        toAdd << QLatin1String("QSQLITE_BUSY_TIMEOUT=0");

        if (!connectOptions.isEmpty())
        {
            connectOptions += QLatin1Char(';');
        }

        connectOptions += toAdd.join(QLatin1Char(';'));
    }

    database.setDatabaseName(parameters.databaseNameCore);
    database.setConnectOptions(connectOptions);
    database.setHostName(parameters.hostName);
    database.setPort(parameters.port);
    database.setUserName(parameters.userName);
    database.setPassword(parameters.password);

    return database;
}

void BdEngineBackendPrivate::closeDatabaseForThread()
{
    if (threadDataStorage.hasLocalData())
    {
        threadDataStorage.localData()->closeDatabase();
    }
}

QSqlError BdEngineBackendPrivate::databaseErrorForThread()
{
    if (threadDataStorage.hasLocalData())
    {
        return threadDataStorage.localData()->lastError;
    }

    return QSqlError();
}

bool BdEngineBackendPrivate::resetDatabaseForThread()
{
    int tc = 0;

    if (threadDataStorage.hasLocalData())
    {
        tc = threadDataStorage.localData()->transactionCount;

        closeDatabaseForThread();
        databaseForThread();
    }

    return ((bool)tc);
}

void BdEngineBackendPrivate::setDatabaseErrorForThread(const QSqlError& lastError)
{
    if (threadDataStorage.hasLocalData())
    {
        threadDataStorage.localData()->lastError = lastError;
    }
}

QString BdEngineBackendPrivate::connectionName()
{
    return (backendName + QString::number((quintptr)QThread::currentThread()));
}

bool BdEngineBackendPrivate::incrementTransactionCount()
{
    return (!threadDataStorage.localData()->transactionCount++);
}

bool BdEngineBackendPrivate::decrementTransactionCount()
{
    // Clamp at zero: an unpaired call must not corrupt the count.

    if (!threadDataStorage.hasLocalData() ||
        (threadDataStorage.localData()->transactionCount <= 0))
    {
        return false;
    }

    return (!--threadDataStorage.localData()->transactionCount);
}

bool BdEngineBackendPrivate::isInMainThread() const
{
    return (QThread::currentThread() == QCoreApplication::instance()->thread());
}

bool BdEngineBackendPrivate::isInUIThread() const
{
    QApplication* const app = qobject_cast<QApplication*>(QCoreApplication::instance());

    if (!app)
    {
        return false;
    }

    return (QThread::currentThread() == app->thread());
}

} // namespace Digikam
