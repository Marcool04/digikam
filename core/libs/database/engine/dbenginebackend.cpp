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

BdEngineBackend::BdEngineBackend(const QString& backendName,
                                 DbEngineLocking* const locking)
    : d_ptr(new BdEngineBackendPrivate(this))
{
    d_ptr->init(backendName, locking);
}

BdEngineBackend::BdEngineBackend(const QString& backendName,
                                 DbEngineLocking* const locking,
                                 BdEngineBackendPrivate& dd)
    : d_ptr(&dd)
{
    d_ptr->init(backendName, locking);
}

BdEngineBackend::~BdEngineBackend()
{
    Q_D(BdEngineBackend);

    close();

    delete d;
}

void BdEngineBackend::setDbEngineErrorHandler(DbEngineErrorHandler* const handler)
{
    Q_D(BdEngineBackend);

    delete d->errorHandler;

    d->errorHandler = handler;
}

bool BdEngineBackend::isCompatible(const DbEngineParameters& parameters)
{
    return QSqlDatabase::drivers().contains(parameters.databaseType);
}

bool BdEngineBackend::checkOrSetWALMode()
{
    Q_D(BdEngineBackend);

    if (!d->parameters.isSQLite())
    {
        return false;
    }

    QList<QVariant> values;

    execSql(QString::fromUtf8("PRAGMA journal_mode;"), &values);

    // cppcheck-suppress knownConditionTrueFalse
    if (values.isEmpty())
    {
        return false;
    }

    QSqlDatabase db = d->databaseForThread();
    QString walMode = values.constFirst().toString().toUpper();
    QString dbName  = QUrl::fromLocalFile(db.databaseName()).fileName();

    if       (walMode == QLatin1String("DELETE"))
    {
        if (d->parameters.walMode)
        {
            execSql(QString::fromUtf8("PRAGMA journal_mode=WAL;"), &values);
        }
        else
        {
            qCDebug(DIGIKAM_DBENGINE_LOG) << "WAL mode is disabled for" << dbName;

            return false;
        }
    }
    else  if (walMode == QLatin1String("WAL"))
    {
        if (!d->parameters.walMode)
        {
            execSql(QString::fromUtf8("PRAGMA journal_mode=DELETE;"), &values);
        }
        else
        {
            qCDebug(DIGIKAM_DBENGINE_LOG) << "WAL mode is enabled for" << dbName;

            return true;
        }
    }

    if (values.isEmpty())
    {
        return false;
    }

    walMode      = values.constFirst().toString().toUpper();
    bool newMode = (walMode == QLatin1String("WAL"));

    qCDebug(DIGIKAM_DBENGINE_LOG) << "WAL mode is set to" << newMode
                                  << "for" << dbName;

    return newMode;
}

bool BdEngineBackend::open(const DbEngineParameters& parameters)
{
    Q_D(BdEngineBackend);
    d->parameters = parameters;

    // This will make possibly opened thread dbs reload at next access

    d->currentValidity++;

    int retries = 0;

    Q_FOREVER
    {
        QSqlDatabase database = d->databaseForThread();

        if (!database.isOpen())
        {
/*
            qCDebug(DIGIKAM_DBENGINE_LOG) << "Error while opening the database. Trying again.";
*/
            if (connectionErrorHandling(retries++))
            {
                continue;
            }
            else
            {
                return false;
            }
        }
        else
        {
            break;
        }
    }

    d->status = Open;

    return true;
}

void BdEngineBackend::close()
{
    Q_D(BdEngineBackend);

    d->closeDatabaseForThread();
    d->status = Unavailable;
}

BdEngineBackend::Status BdEngineBackend::status() const
{
    Q_D(const BdEngineBackend);

    return d->status;
}

} // namespace Digikam

#include "moc_dbenginebackend.cpp"
