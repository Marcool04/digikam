/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2007-03-18
 * Description : Database Engine storage container for connection parameters.
 *
 * SPDX-FileCopyrightText: 2007-2008 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText:      2018 by Mario Frank    <mario dot frank at uni minus potsdam dot de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QString>
#include <QtGlobal>
#include <QUrl>

// Local includes

#include "digikam_export.h"
#include "dbengineconfig.h"

namespace Digikam
{

/**
 * This class encapsulates all parameters needed to establish
 * a connection to a database (inspired by the API of Qt::Sql).
 * The values can be read from and written to a QUrl.
 */
class DIGIKAM_EXPORT DbEngineParameters
{

public:

    /**
     * Create database parameters with the given connection settings.
     */
    DbEngineParameters(const QString& _type,
                       const QString& _databaseNameCore,
                       const QString& _connectOptions = QString(),
                       const QString& _hostName = QString(),
                       int            _port = -1,
                       bool           _walMode = false,
                       bool           _internalServer = false,
                       const QString& _userName = QString(),
                       const QString& _password = QString(),
                       const QString& _databaseNameThumbnails = QString(),
                       const QString& _databaseNameFace = QString(),
                       const QString& _databaseNameSimilarity = QString(),
                       const QString& _internalServerDBPath = QString(),
                       const QString& _internalServerMariaDBInitCmd = QString(),
                       const QString& _internalServerMariaDBAdminCmd = QString(),
                       const QString& _internalServerMariaDBServerCmd = QString(),
                       const QString& _internalServerMariaDBUpgradeCmd = QString());

    /**
     * Default constructor creating empty parameters.
     */
    DbEngineParameters() = default;;

    /**
     * QUrl helpers.
     */
    explicit DbEngineParameters(const QUrl& url);
    void insertInUrl(QUrl& url)                                 const;
    static void removeFromUrl(QUrl& url);

    /**
     * Return true if these parameters are identical to the other ones.
     */
    bool operator==(const DbEngineParameters& other)            const;

    /**
     * Return true if these parameters are different from the other ones.
     */
    bool operator!=(const DbEngineParameters& other)            const;

    /**
     * Performs basic checks that the parameters are not empty and have the information
     * required for the databaseType.
     */
    bool    isValid()                                           const;

    /**
     * Return true if the parameters target a SQLite database.
     */
    bool    isSQLite()                                          const;

    /**
     * Return true if the parameters target a MariaDB or MySQL database.
     */
    bool    isMariaDB()                                         const;

    /**
     * Return true if the parameters target a PostgreSQL database.
     */
    bool    isPostgreSQL()                                      const;

    /**
     * Return the SQLite database file path, or a null string if not using SQLite.
     */
    QString SQLiteDatabaseFile()                                const;

    /**
     *  Returns the databaseType designating the said database.
     *  If you have a DbEngineParameters object already, you can use isSQLite() as well.
     *  These strings are identical to the driver identifiers in the Qt SQL module.
     */
    static QString SQLiteDatabaseType();
    static QString MariaDBDatabaseType();
    static QString PostgreSQLDatabaseType();

    /**
     * Creates a unique hash of the values stored in this object.
     */
    QByteArray hash()                                           const;

    /**
     * Return a set of default parameters for the given type. For MariaDB, it return internal server configuration.
     */
    static DbEngineParameters defaultParameters(const QString& databaseType);

    /**
     * Return the parameters read from the configuration file in the given group.
     */
    static DbEngineParameters parametersFromConfig(const QString& configGroup = QString());

    /**
     * Read and write parameters from config. You can specify the group,
     * or use the default value.
     */
    void readFromConfig(const QString& configGroup = QString());
    void writeToConfig(const QString& configGroup = QString())  const;

    /**
     * @note In case of SQLite, the database name typically is a file.
     * For non-SQLite, this simply handle the database name.
     */
    QString getCoreDatabaseNameOrDir()                          const;
    QString getThumbsDatabaseNameOrDir()                        const;
    QString getFaceDatabaseNameOrDir()                          const;
    QString getSimilarityDatabaseNameOrDir()                    const;

    /**
     * Use these methods if you set a file or a folder.
     */
    void setCoreDatabasePath(const QString& folderOrFileOrName);
    void setThumbsDatabasePath(const QString& folderOrFileOrName);
    void setFaceDatabasePath(const QString& folderOrFileOrName);
    void setSimilarityDatabasePath(const QString& folderOrFileOrName);

    /**
     * Return the core database file path for SQLite from the given folder or file.
     */
    static QString coreDatabaseFileSQLite(const QString& folderOrFile);

    /**
     * Return the thumbnails database file path for SQLite from the given folder or file.
     */
    static QString thumbnailDatabaseFileSQLite(const QString& folderOrFile);

    /**
     * Return the face database file path for SQLite from the given folder or file.
     */
    static QString faceDatabaseFileSQLite(const QString& folderOrFile);

    /**
     * Return the similarity database file path for SQLite from the given folder or file.
     */
    static QString similarityDatabaseFileSQLite(const QString& folderOrFile);

    /**
     * Return the directory of the SQLite core database file path.
     */

    static QString coreDatabaseDirectorySQLite(const QString& path);

    /**
     * Return the directory of the SQLite thumbnails database file path.
     */
    static QString thumbnailDatabaseDirectorySQLite(const QString& path);

    /**
     * Return the directory of the SQLite face database file path.
     */
    static QString faceDatabaseDirectorySQLite(const QString& path);

    /**
     * Return the directory of the SQLite similarity database file path.
     */
    static QString similarityDatabaseDirectorySQLite(const QString& path);

    /**
     * For MariaDB internal server: manage the database path to store database files.
     */
    void    setInternalServerPath(const QString& path);
    QString internalServerPath()                                const;

    /**
     * Replaces databaseName with databaseNameThumbnails.
     */
    DbEngineParameters thumbnailParameters()                    const;

    /**
     * Replaces databaseName with databaseNameFace.
     */
    DbEngineParameters faceParameters()                         const;

    /**
     * Replaces databaseName with databaseNameFace.
     */
    DbEngineParameters similarityParameters()                   const;

    /**
     * Perform the migration checks from legacy configuration entries and fill the empty values with defaults.
     */
    void legacyAndDefaultChecks(const QString& suggestedPath = QString());
    /**
     * Remove the legacy configuration entries from the configuration file.
     */
    void removeLegacyConfig();

    /**
     * Convenience methods to create a DbEngineParameters object for an
     * SQLITE database specified by the local file path.
     */
    static DbEngineParameters parametersForSQLite(const QString& databaseFile);
    static DbEngineParameters parametersForSQLiteDefaultFile(const QString& directory);

    /**
     * Return the hidden path from home directory to store private
     * data used by internal MariaDB server.
     */
    static QString serverPrivatePath();

    /**
     * Return the default MariaDB initialization command name (Internal server only).
     */
    static QString defaultMariaDBInitCmd();

    /**
     * Return the default MariaDB server administration name (Internal server only).
     */
    static QString defaultMariaDBAdminCmd();

    /**
     * Return the default MariaDB server command name (Internal server only).
     */
    static QString defaultMariaDBServerCmd();

    /**
     * Return the default MariaDB upgrade command name (Internal server only).
     */
    static QString defaultMariaDBUpgradeCmd();

public:

    /**
     * The connection settings used to establish the database connection.
     */
    QString databaseType;
    QString databaseNameCore;
    QString connectOptions;
    QString hostName;
    int     port            = -1;
    bool    walMode         = false;
    bool    internalServer  = false;
    QString userName;
    QString password;

    QString databaseNameThumbnails;
    QString databaseNameFace;
    QString databaseNameSimilarity;
    QString internalServerDBPath;

    /**
     * For PostgreSQL: schema names of the four logical databases
     * inside the same PostgreSQL cluster. Empty means "public".
     */
    QString schemaNameCore;
    QString schemaNameThumbnails;
    QString schemaNameFace;
    QString schemaNameSimilarity;

    /**
     * Settings stored in config file and used only with internal server at runtime
     * to start server instance or init database tables.
     */
    QString internalServerMariaDBInitCmd;
    QString internalServerMariaDBAdminCmd;
    QString internalServerMariaDBServerCmd;
    QString internalServerMariaDBUpgradeCmd;
};

/**
 * QDebug stream operator to output the database parameters.
 */
DIGIKAM_EXPORT QDebug operator<<(QDebug dbg, const DbEngineParameters& t);

} // namespace Digikam
