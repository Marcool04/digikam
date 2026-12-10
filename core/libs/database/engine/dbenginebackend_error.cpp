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

bool BdEngineBackendPrivate::reconnectOnError() const
{
    return parameters.isMariaDB();
}

bool BdEngineBackendPrivate::isSQLiteLockError(const QSqlQuery& query) const
{
    return (
            parameters.isSQLite() &&
            (
             (query.lastError().nativeErrorCode() == QLatin1String("5"))   /*SQLITE_BUSY*/             ||
             (query.lastError().nativeErrorCode() == QLatin1String("6"))   /*SQLITE_LOCKED*/           ||
             (query.lastError().nativeErrorCode() == QLatin1String("517")) /*SQLITE_BUSY_SNAPSHOT*/    ||
             (query.lastError().nativeErrorCode() == QLatin1String("262")) /*SQLITE_LOCKED_SHAREDCACHE*/
            )
           );
}

bool BdEngineBackendPrivate::isSQLiteLockTransactionError(const QSqlError& lastError) const
{
    return (
            parameters.isSQLite()                                     &&
            (lastError.type()         == QSqlError::TransactionError) &&
            (lastError.databaseText() == QLatin1String("database is locked"))
           );

    // wouldn't it be great if they gave us the database error number...
}

bool BdEngineBackendPrivate::isConnectionError(const QSqlQuery& query) const
{
    // the backend returns connection error e.g. for Constraint Failed errors.

    if (parameters.isSQLite())
    {
        return false;
    }

    return (
            (query.lastError().type()            == QSqlError::ConnectionError) ||
            (query.lastError().nativeErrorCode() == QLatin1String("2006"))
           );
}

bool BdEngineBackendPrivate::needToConsultUserForError(const QSqlQuery&) const
{
    // no such conditions found and defined as yet

    return false;
}

bool BdEngineBackendPrivate::needToHandleWithErrorHandler(const QSqlQuery& query) const
{
    // cppcheck-suppress knownConditionTrueFalse
    return (isConnectionError(query) || needToConsultUserForError(query));
}

bool BdEngineBackendPrivate::checkRetrySQLiteLockError(int retries)
{
    if (!(retries % 25))
    {
        qCDebug(DIGIKAM_DBENGINE_LOG) << "Database is locked. Waited" << retries*10;
    }

    const int uiMaxRetries = 50;
    const int maxRetries   = 1000;

    if (retries > qMax(uiMaxRetries, maxRetries))
    {
        if (retries > (isInUIThread() ? uiMaxRetries : maxRetries))
        {
            qCWarning(DIGIKAM_DBENGINE_LOG) << "Detected locked database file. There is an active transaction. "
                                               "Waited but giving up now.";

            return false;
        }
    }

    BusyWaiter waiter(this);
    waiter.wait(10);

    return true;
}

void BdEngineBackendPrivate::debugOutputFailedQuery(const QSqlQuery& query) const
{
    qCDebug(DIGIKAM_DBENGINE_LOG) << "Failure executing query:\n"
                                  << query.executedQuery()
                                  << "\nError messages:" << query.lastError().driverText() << query.lastError().databaseText()
                                  << query.lastError().nativeErrorCode() << query.lastError().type()
                                  << "\nBound values: " << query.boundValues();
}

void BdEngineBackendPrivate::debugOutputFailedTransaction(const QSqlError& error) const
{
    qCDebug(DIGIKAM_DBENGINE_LOG) << "Failure executing transaction. Error messages:\n"
                                  << error.driverText() << error.databaseText()
                                  << error.nativeErrorCode() << error.type();
}

void BdEngineBackendPrivate::transactionFinished()
{
    // wakes up any BusyWaiter waiting on the busyWaitCondVar.
    // Possibly called under d->lock->mutex lock, so we do not lock the busyWaitMutex

    busyWaitCondVar.wakeOne();
}

/**
 * Set the wait flag to queryStatus. Typically, call this with Wait.
 */
void BdEngineBackendPrivate::setQueryOperationFlag(BdEngineBackend::QueryOperationStatus _status)
{
    // Enforce lock order (first main mutex, second error lock mutex)

    QMutexLocker l(&errorLockMutex);

    // this change must be done under errorLockMutex lock

    errorLockOperationStatus = _status;
    operationStatus          = _status;
}

/**
 * Set the wait flag to queryStatus and wake all waiting threads.
 * Typically, call wakeAll with status ExecuteNormal or AbortQueries.
 */
void BdEngineBackendPrivate::queryOperationWakeAll(BdEngineBackend::QueryOperationStatus _status)
{
    QMutexLocker l(&errorLockMutex);
    operationStatus          = _status;
    errorLockOperationStatus = _status;
    errorLockCondVar.wakeAll();
}

bool BdEngineBackendPrivate::checkOperationStatus()
{
    while (operationStatus == BdEngineBackend::Wait)
    {
        ErrorLocker locker(this);
        locker.wait();
    }

    if      (operationStatus == BdEngineBackend::ExecuteNormal)
    {
        return true;
    }
    else if (operationStatus == BdEngineBackend::AbortQueries)
    {
        return false;
    }

    return false;
}

/**
 * Returns true if the query shall be retried.
 */
bool BdEngineBackendPrivate::handleWithErrorHandler(const QSqlQuery* const query)
{
    if (errorHandler)
    {
        setQueryOperationFlag(BdEngineBackend::Wait);

        ErrorLocker locker(this);
        bool called         = false;
        QSqlError lastError = query ? query->lastError() : databaseForThread().lastError();
        QString lastQuery   = query ? query->lastQuery() : QString();

        if      (!query || isConnectionError(*query))
        {
            called = QMetaObject::invokeMethod(errorHandler, "connectionError",
                                               Qt::AutoConnection,
                                               Q_ARG(DbEngineErrorAnswer*, this),
                                               Q_ARG(QSqlError, lastError),
                                               Q_ARG(QString, lastQuery));
        }
        // cppcheck-suppress knownConditionTrueFalse
        else if (needToConsultUserForError(*query))
        {
            called = QMetaObject::invokeMethod(errorHandler, "consultUserForError",
                                               Qt::AutoConnection,
                                               Q_ARG(DbEngineErrorAnswer*, this),
                                               Q_ARG(QSqlError, lastError),
                                               Q_ARG(QString, lastQuery));
        }
        else
        {
            // unclear what to do.

            errorLockOperationStatus = BdEngineBackend::ExecuteNormal;
            operationStatus          = BdEngineBackend::ExecuteNormal;

            return true;
        }

        if (called)
        {
            locker.wait();
        }
        else
        {
            qCWarning(DIGIKAM_DBENGINE_LOG) << "Failed to invoke DbEngineErrorHandler. Aborting all queries.";
            operationStatus = BdEngineBackend::AbortQueries;
        }

        switch (operationStatus)
        {
            case BdEngineBackend::ExecuteNormal:
            case BdEngineBackend::Wait:
            {
                return true;
            }
            case BdEngineBackend::AbortQueries:
            {
                return false;
            }
        }
    }
    else
    {
        // TODO check if it's better to use an own error handler for kio slaves.
        // But for now, close only the database in the hope, that the next
        // access will be successful.

        closeDatabaseForThread();
    }

    return false;
}

void BdEngineBackendPrivate::connectionErrorContinueQueries()
{
    // Attention: called from out of context, maybe without any lock

    QMutexLocker l(&lock->mutex);
    queryOperationWakeAll(BdEngineBackend::ExecuteNormal);
}

void BdEngineBackendPrivate::connectionErrorAbortQueries()
{
    // Attention: called from out of context, maybe without any lock

    QMutexLocker l(&lock->mutex);
    queryOperationWakeAll(BdEngineBackend::AbortQueries);
}

} // namespace Digikam
