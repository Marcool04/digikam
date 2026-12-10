/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-03-18
 * Description : Database Engine storage container for connection parameters.
 *
 * SPDX-FileCopyrightText: 2007-2008 by Marcel Wiesweg  <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2010      by Holger Foerster <hamsi2k at freenet dot de>
 * SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier  <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2018      by Mario Frank     <mario dot frank at uni minus potsdam dot de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dbengineparameters_p.h"

namespace Digikam
{

DbEngineParameters DbEngineParameters::parametersFromConfig(const QString& configGroup)
{
    DbEngineParameters parameters;
    parameters.readFromConfig(configGroup);

    return parameters;
}

void DbEngineParameters::readFromConfig(const QString& configGroup)
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group;

    if (configGroup.isNull())
    {
        group = config->group(configGroupDatabase);
    }
    else
    {
        group = config->group(configGroup);
    }

    databaseType = group.readEntry(configDatabaseType, QString());

    if (isSQLite())     // see bug #267131
    {
        databaseNameCore          = group.readPathEntry(configDatabaseName,                      QString());
        databaseNameThumbnails    = group.readPathEntry(configDatabaseNameThumbnails,            QString());
        databaseNameFace          = group.readPathEntry(configDatabaseNameFace,                  QString());
        databaseNameSimilarity    = group.readPathEntry(configDatabaseNameSimilarity,            QString());
        walMode                   = group.readEntry(configDatabaseWALMode,                       true);
    }
    else
    {
        databaseNameCore          = group.readEntry(configDatabaseName,                          QString());
        databaseNameThumbnails    = group.readEntry(configDatabaseNameThumbnails,                QString());
        databaseNameFace          = group.readEntry(configDatabaseNameFace,                      QString());
        databaseNameSimilarity    = group.readEntry(configDatabaseNameSimilarity,                QString());
    }

    hostName                      = group.readEntry(configDatabaseHostName,                      QString());
    port                          = group.readEntry(configDatabasePort,                          -1);
    userName                      = group.readEntry(configDatabaseUsername,                      QString());

    schemaNameCore                = group.readEntry(configDatabaseSchemaCore,                    QString());
    schemaNameThumbnails          = group.readEntry(configDatabaseSchemaThumbnails,              QString());
    schemaNameFace                = group.readEntry(configDatabaseSchemaFace,                    QString());
    schemaNameSimilarity          = group.readEntry(configDatabaseSchemaSimilarity,              QString());

    if (isPostgreSQL())
    {
        // Normalize missing/empty schema entries to the PostgreSQL default schema.

        if (schemaNameCore.isEmpty())
        {
            schemaNameCore = QLatin1String("public");
        }

        if (schemaNameThumbnails.isEmpty())
        {
            schemaNameThumbnails = QLatin1String("public");
        }

        if (schemaNameFace.isEmpty())
        {
            schemaNameFace = QLatin1String("public");
        }

        if (schemaNameSimilarity.isEmpty())
        {
            schemaNameSimilarity = QLatin1String("public");
        }
    }

    // Non encrypted password for compatibility.

    password                      = group.readEntry(configDatabasePassword,                      QString());

    if (password.isEmpty())
    {
        password                  = group.readEntry(configDatabaseEncryptedPassword,             QString());

        if (!password.isEmpty())
        {
            O0SimpleCrypt crypto(QCryptographicHash::hash(configDatabaseEncryptedPassword.latin1(),
                                                          QCryptographicHash::Sha1).toULongLong());
            password = crypto.decryptToString(password);
        }
    }

    connectOptions                = group.readEntry(configDatabaseConnectOptions,                QString());

#if defined(HAVE_MARIADBSUPPORT) && defined(HAVE_INTERNALMARIADB)

    if (isSQLite())
    {
        internalServer                = group.readEntry(configInternalDatabaseServer,                false);
        internalServerDBPath          = group.readEntry(configInternalDatabaseServerPath,            QString());
        internalServerMariaDBInitCmd    = group.readEntry(configInternalDatabaseServerMariaDBInitCmd,    QString());
        internalServerMariaDBAdminCmd   = group.readEntry(configInternalDatabaseServerMariaDBAdminCmd,   QString());
        internalServerMariaDBServerCmd  = group.readEntry(configInternalDatabaseServerMariaDBServerCmd,  QString());
        internalServerMariaDBUpgradeCmd = group.readEntry(configInternalDatabaseServerMariaDBUpgradeCmd, QString());
    }
    else
    {
        internalServer                = group.readEntry(configInternalDatabaseServer,                false);
        internalServerDBPath          = group.readEntry(configInternalDatabaseServerPath,            serverPrivatePath());
        internalServerMariaDBInitCmd    = group.readEntry(configInternalDatabaseServerMariaDBInitCmd,    defaultMariaDBInitCmd());
        internalServerMariaDBAdminCmd   = group.readEntry(configInternalDatabaseServerMariaDBAdminCmd,   defaultMariaDBAdminCmd());
        internalServerMariaDBServerCmd  = group.readEntry(configInternalDatabaseServerMariaDBServerCmd,  defaultMariaDBServerCmd());
        internalServerMariaDBUpgradeCmd = group.readEntry(configInternalDatabaseServerMariaDBUpgradeCmd, defaultMariaDBUpgradeCmd());
    }

#else

    internalServer                = false;

#endif

    if (isSQLite() && !databaseNameCore.isNull())
    {
        QString orgName = databaseNameCore;
        setCoreDatabasePath(orgName);
        setThumbsDatabasePath(orgName);
        setFaceDatabasePath(orgName);
        setSimilarityDatabasePath(orgName);
    }
}

void DbEngineParameters::writeToConfig(const QString& configGroup) const
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group;

    if (configGroup.isNull())
    {
        group = config->group(configGroupDatabase);
    }
    else
    {
        group = config->group(configGroup);
    }

    QString dbName           = getCoreDatabaseNameOrDir();
    QString dbNameThumbs     = getThumbsDatabaseNameOrDir();
    QString dbNameFace       = getFaceDatabaseNameOrDir();
    QString dbNameSimilarity = getSimilarityDatabaseNameOrDir();

    group.writeEntry(configDatabaseType,                          databaseType);
    group.writeEntry(configDatabaseName,                          dbName);
    group.writeEntry(configDatabaseNameThumbnails,                dbNameThumbs);
    group.writeEntry(configDatabaseNameFace,                      dbNameFace);
    group.writeEntry(configDatabaseNameSimilarity,                dbNameSimilarity);
    group.writeEntry(configDatabaseSchemaCore,                    schemaNameCore);
    group.writeEntry(configDatabaseSchemaThumbnails,              schemaNameThumbnails);
    group.writeEntry(configDatabaseSchemaFace,                    schemaNameFace);
    group.writeEntry(configDatabaseSchemaSimilarity,              schemaNameSimilarity);
    group.writeEntry(configDatabaseHostName,                      hostName);
    group.writeEntry(configDatabasePort,                          port);
    group.writeEntry(configDatabaseWALMode,                       walMode);
    group.writeEntry(configDatabaseUsername,                      userName);

    O0SimpleCrypt crypto(QCryptographicHash::hash(configDatabaseEncryptedPassword.latin1(),
                                                  QCryptographicHash::Sha1).toULongLong());
    group.writeEntry(configDatabaseEncryptedPassword,             crypto.encryptToString(password));

    group.writeEntry(configDatabaseConnectOptions,                connectOptions);
    group.writeEntry(configInternalDatabaseServer,                internalServer);
    group.writeEntry(configInternalDatabaseServerPath,            internalServerDBPath);
    group.writeEntry(configInternalDatabaseServerMariaDBInitCmd,    internalServerMariaDBInitCmd);
    group.writeEntry(configInternalDatabaseServerMariaDBAdminCmd,   internalServerMariaDBAdminCmd);
    group.writeEntry(configInternalDatabaseServerMariaDBServerCmd,  internalServerMariaDBServerCmd);
    group.writeEntry(configInternalDatabaseServerMariaDBUpgradeCmd, internalServerMariaDBUpgradeCmd);

    group.deleteEntry(configDatabasePassword);  // Remove non encrypted password
}

void DbEngineParameters::legacyAndDefaultChecks(const QString& suggestedPath)
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();

    // Additional semantic checks for the database section.
    // If the internal server should be started, then the connection options must be reset

    if ((databaseType == QLatin1String("QMYSQL")) && internalServer)
    {
        const QString miscDir      = serverPrivatePath() + QLatin1String("db_misc");
        databaseNameCore           = QLatin1String("digikam");
        databaseNameThumbnails     = QLatin1String("digikam");
        databaseNameFace           = QLatin1String("digikam");
        databaseNameSimilarity     = QLatin1String("digikam");
        internalServer             = true;
        userName                   = QLatin1String("root");
        password.clear();

#ifdef Q_OS_WIN

        hostName                   = QLatin1String("localhost");
        port                       = 3307;
        connectOptions.clear();

#else

        hostName.clear();
        port                       = -1;
        connectOptions             = QString::fromLatin1("UNIX_SOCKET=%1/mysql.socket").arg(miscDir);

#endif

    }

    if (databaseType.isEmpty())
    {
        // Empty 1.3 config: migration from older versions

        KConfigGroup group = config->group(QLatin1String("Album Settings"));

        QString databaseFilePath;

        if      (group.hasKey(configDatabaseFilePathEntry))
        {
            // 1.0 - 1.2 style database file path?

            databaseFilePath = group.readEntry(configDatabaseFilePathEntry, QString());
        }
        else if (group.hasKey(configAlbumPathEntry))
        {
            // <= 0.9 style album path entry?

            databaseFilePath = group.readEntry(configAlbumPathEntry, QString());
        }
        else if (!suggestedPath.isNull())
        {
            databaseFilePath = suggestedPath;
        }

        if (!databaseFilePath.isEmpty())
        {
            *this = parametersForSQLite(coreDatabaseFileSQLite(databaseFilePath));
        }

        // Be aware that schema updating from version <= 0.9 requires reading the "Album Path", so do not remove it here
    }
}

void DbEngineParameters::removeLegacyConfig()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group        = config->group(QLatin1String("Album Settings"));

    if (group.hasKey(configDatabaseFilePathEntry))
    {
        group.deleteEntry(configDatabaseFilePathEntry);
    }

    if (group.hasKey(configAlbumPathEntry))
    {
        group.deleteEntry(configAlbumPathEntry);
    }
}

} // namespace Digikam
