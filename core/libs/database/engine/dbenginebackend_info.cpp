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

QStringList BdEngineBackend::tables()
{
    Q_D(BdEngineBackend);

    QStringList tables = d->databaseForThread().tables();

    // The Qt PostgreSQL driver returns schema-qualified table names
    // ("schema.table") even for tables in the current search_path, whereas
    // callers compare against bare table names (see e.g. schema updaters
    // checking for "Albums").  Strip the schema prefix to keep the
    // MariaDB/SQLite behavior.

    if (d->parameters.isPostgreSQL())
    {
        const QString schema = d->parameters.schemaNameCore.isEmpty()
                               ? QLatin1String("public")
                               : d->parameters.schemaNameCore;

        const QString prefix = schema + QLatin1Char('.');

        for (QString& table : tables)
        {
            if (table.startsWith(prefix, Qt::CaseInsensitive))
            {
                table.remove(0, prefix.size());
            }
        }
    }

    return tables;
}

QSqlError BdEngineBackend::lastSQLError()
{
    Q_D(BdEngineBackend);

    return d->databaseErrorForThread();
}

QString BdEngineBackend::lastError()
{
    Q_D(BdEngineBackend);

    return d->databaseForThread().lastError().text();
}

int BdEngineBackend::maximumBoundValues() const
{
    Q_D(const BdEngineBackend);

    if (d->parameters.isSQLite())
    {
        return 999;   // SQLITE_MAX_VARIABLE_NUMBER
    }
    else
    {
        return 65535; // MariaDB and PostgreSQL (65535 bound parameters limit)
    }
}

void BdEngineBackend::setForeignKeyChecks(bool check)
{
    // cppcheck-suppress constVariablePointer
    Q_D(BdEngineBackend);

    // NOTE: only MariaDB has an unprivileged way to defer foreign key
    // checks (a session variable). PostgreSQL has no equivalent: the
    // obvious SET session_replication_role requires the superuser, and
    // a foreign key violation on single rows cannot be tolerated. The
    // PostgreSQL schema therefore omits the constraint that motivated
    // this call (see the Albums table comment in dbconfig.xml), and this
    // call is a no-op there, as it already is for SQLite.

    if (d->parameters.isMariaDB())
    {
        if (check)
        {
            execSql(QLatin1String("SET FOREIGN_KEY_CHECKS=1;"));
        }
        else
        {
            execSql(QLatin1String("SET FOREIGN_KEY_CHECKS=0;"));
        }
    }
}

QDateTime BdEngineBackend::asDBDateTime(const QDateTime& dateTime) const
{
    Q_D(const BdEngineBackend);

    if (d->parameters.isSQLite())
    {
        return asDateTimeLocal(dateTime);
    }
    else
    {
        // MariaDB and PostgreSQL store timestamps as UTC.

        return asDateTimeUTC(dateTime);
    }
}

} // namespace Digikam
