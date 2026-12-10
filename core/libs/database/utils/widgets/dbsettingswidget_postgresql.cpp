/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-25
 * Description : database settings widget - PostgreSQL server specifics
 *
 * SPDX-FileCopyrightText: 2026 by Alexander Shishenko <alex at shishenko dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbsettingswidget_p.h"

// Qt includes

#include <QHash>
#include <QSqlQuery>

namespace Digikam
{

void DatabaseSettingsWidget::slotResetPostgreSQLServerDBNames()
{
    d->dbNameCore->setText(QLatin1String("digikam"));
    d->dbNameThumbs->setFileDlgPath(QLatin1String("digikam_thumbnails"));
    d->dbNameFace->setText(QLatin1String("digikam_face"));
    d->dbNameSimilarity->setText(QLatin1String("digikam_similarity"));
    d->schemaNameCore->setText(QLatin1String("public"));
    d->schemaNameThumbnails->setText(QLatin1String("public"));
    d->schemaNameFace->setText(QLatin1String("public"));
    d->schemaNameSimilarity->setText(QLatin1String("public"));
}

bool DatabaseSettingsWidget::checkPostgreSQLServerConnectionConfig(QString& error)
{
    if (d->hostName->text().isEmpty())
    {
        error = i18n("The server hostname is empty");
        return false;
    }

    if (d->userName->text().isEmpty())
    {
        error = i18n("The server user name is empty");
        return false;
    }

    return true;
}

bool DatabaseSettingsWidget::checkPostgreSQLServerDbNamesConfig(QString& error)
{
    if (d->dbNameCore->text().isEmpty())
    {
        error = i18n("The core database name is empty");
        return false;
    }

    if (d->dbNameThumbs->fileDlgPath().isEmpty())
    {
        error = i18n("The thumbnails database name is empty");
        return false;
    }

    if (d->dbNameFace->text().isEmpty())
    {
        error = i18n("The face database name is empty");
        return false;
    }

    if (d->dbNameSimilarity->text().isEmpty())
    {
        error = i18n("The similarity database name is empty");
        return false;
    }

    QRegularExpression schemaRx(QLatin1String("^[A-Za-z_][A-Za-z0-9_$]*$"));

    const QStringList schemas =
    {
        d->schemaNameCore->text(),
        d->schemaNameThumbnails->text(),
        d->schemaNameFace->text(),
        d->schemaNameSimilarity->text()
    };

    for (const QString& schema : schemas)
    {
        if (schema.isEmpty())
        {
            error = i18n("A database schema name is empty");
            return false;
        }

        if (!schemaRx.match(schema).hasMatch())
        {
            error = i18n("The database schema name \"%1\" is not a valid PostgreSQL identifier", schema);
            return false;
        }
    }

    // Two logical databases may share the same physical database when they use
    // different schemas, but the same database AND schema is a collision.

    const QStringList dbNames =
    {
        d->dbNameCore->text(),
        d->dbNameThumbs->fileDlgPath(),
        d->dbNameFace->text(),
        d->dbNameSimilarity->text()
    };

    QHash<QString, QStringList> schemasPerDbName;

    for (int i = 0 ; i < dbNames.size() ; ++i)
    {
        schemasPerDbName[dbNames[i]].append(schemas[i]);
    }

    for (QHash<QString, QStringList>::const_iterator it = schemasPerDbName.constBegin() ;
         it != schemasPerDbName.constEnd() ; ++it)
    {
        const QStringList dbSchemas = it.value();

        for (int i = 0 ; i < dbSchemas.size() ; ++i)
        {
            for (int j = i + 1 ; j < dbSchemas.size() ; ++j)
            {
                if (dbSchemas[i] == dbSchemas[j])
                {
                    error = i18n("The database \"%1\" uses the schema \"%2\" for more than one digiKam database. "
                                 "Two databases sharing one physical database must use different schemas",
                                 it.key(), dbSchemas[i]);
                    return false;
                }
            }
        }
    }

    return true;
}

bool DatabaseSettingsWidget::checkPostgreSQLServerConnection(QString& error)
{
    if (!checkPostgreSQLServerConnectionConfig(error))
    {
        return false;
    }

    bool result = false;

    qApp->setOverrideCursor(Qt::WaitCursor);

    QString databaseID(QLatin1String("ConnectionTest"));

    {
        QSqlDatabase testDatabase = QSqlDatabase::addDatabase(databaseBackend(), databaseID);

        DbEngineParameters prm = getDbEngineParameters();
        qCDebug(DIGIKAM_DATABASE_LOG) << "Testing DB connection (" << databaseID << ") with these settings:";
        qCDebug(DIGIKAM_DATABASE_LOG) << prm;

        testDatabase.setHostName(prm.hostName);
        testDatabase.setPort(prm.port);
        testDatabase.setUserName(prm.userName);
        testDatabase.setPassword(prm.password);

        // A PostgreSQL connection without a target database fails, so always
        // set the core database name, unlike the MariaDB connection test which
        // connects to the server default.

        testDatabase.setDatabaseName(prm.databaseNameCore);
        testDatabase.setConnectOptions(prm.connectOptions);

        result = testDatabase.open();
        error  = testDatabase.lastError().text();

        if (result)
        {
            QSqlQuery query(testDatabase);

            if (!query.exec(QLatin1String("SELECT 1")))
            {
                result = false;
                error  = query.lastError().text();
            }
        }

        testDatabase.close();
    }

    QSqlDatabase::removeDatabase(databaseID);

    qApp->restoreOverrideCursor();

    return result;
}

} // namespace Digikam
