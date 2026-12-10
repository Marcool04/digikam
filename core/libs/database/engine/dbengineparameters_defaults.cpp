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

DbEngineParameters DbEngineParameters::defaultParameters(const QString& databaseType)
{
    DbEngineParameters parameters;

    // PostgreSQL uses one cluster with one database per logical storage,
    // separated by schemas. Defaults do not need the internal server.

    if (databaseType == QLatin1String("QPSQL"))
    {
        parameters.databaseType           = databaseType;
        parameters.databaseNameCore       = QLatin1String("digikam");
        parameters.databaseNameThumbnails = QLatin1String("digikam_thumbnails");
        parameters.databaseNameFace       = QLatin1String("digikam_face");
        parameters.databaseNameSimilarity = QLatin1String("digikam_similarity");
        parameters.hostName               = QLatin1String("localhost");
        parameters.port                   = 5432;
        parameters.schemaNameCore         = QLatin1String("public");
        parameters.schemaNameThumbnails   = QLatin1String("public");
        parameters.schemaNameFace         = QLatin1String("public");
        parameters.schemaNameSimilarity   = QLatin1String("public");
        parameters.walMode                = false;
        parameters.internalServer         = false;

        return parameters;
    }

    // only the database name is needed

    DbEngineConfigSettings config              = DbEngineConfig::element(databaseType);
    parameters.databaseType                    = databaseType;
    parameters.databaseNameCore                = config.databaseName;
    parameters.databaseNameThumbnails          = config.databaseName;
    parameters.databaseNameFace                = config.databaseName;
    parameters.databaseNameSimilarity          = config.databaseName;
    parameters.userName                        = config.userName;
    parameters.password                        = config.password;
    parameters.walMode                         = false;
    parameters.internalServer                  = (databaseType == QLatin1String("QMYSQL"));
    parameters.internalServerDBPath            = (databaseType == QLatin1String("QMYSQL")) ? serverPrivatePath()        : QString();
    parameters.internalServerMariaDBInitCmd    = (databaseType == QLatin1String("QMYSQL")) ? defaultMariaDBInitCmd()    : QString();
    parameters.internalServerMariaDBAdminCmd   = (databaseType == QLatin1String("QMYSQL")) ? defaultMariaDBAdminCmd()   : QString();
    parameters.internalServerMariaDBServerCmd  = (databaseType == QLatin1String("QMYSQL")) ? defaultMariaDBServerCmd()  : QString();
    parameters.internalServerMariaDBUpgradeCmd = (databaseType == QLatin1String("QMYSQL")) ? defaultMariaDBUpgradeCmd() : QString();

    QString hostName                           = config.hostName;
    QString port                               = config.port;
    QString connectOptions                     = config.connectOptions;

#ifdef Q_OS_WIN

    hostName.replace(QLatin1String("$$DBHOSTNAME$$"),      (databaseType == QLatin1String("QMYSQL"))
                                                           ? QLatin1String("localhost")
                                                           : QString());

    port.replace(QLatin1String("$$DBPORT$$"),              (databaseType == QLatin1String("QMYSQL"))
                                                           ? QLatin1String("3307")
                                                           : QLatin1String("-1"));

    connectOptions.replace(QLatin1String("$$DBOPTIONS$$"), QString());

#else

    hostName.replace(QLatin1String("$$DBHOSTNAME$$"),      QString());

    port.replace(QLatin1String("$$DBPORT$$"),              QLatin1String("-1"));

    const QString miscDir                 = serverPrivatePath() + QLatin1String("db_misc");
    connectOptions.replace(QLatin1String("$$DBOPTIONS$$"), (databaseType == QLatin1String("QMYSQL"))
                                                           ? QString::fromLatin1("UNIX_SOCKET=%1/mysql.socket").arg(miscDir)
                                                           : QString());
#endif

    parameters.hostName                   = hostName;
    parameters.port                       = port.toInt();
    parameters.connectOptions             = connectOptions;

    qCDebug(DIGIKAM_DBENGINE_LOG) << "ConnectOptions " << parameters.connectOptions;

    return parameters;
}

DbEngineParameters DbEngineParameters::thumbnailParameters() const
{
    DbEngineParameters params = *this;
    params.databaseNameCore   = databaseNameThumbnails;
    params.schemaNameCore     = schemaNameThumbnails;

    return params;
}

DbEngineParameters DbEngineParameters::faceParameters() const
{
    DbEngineParameters params = *this;
    params.databaseNameCore   = databaseNameFace;
    params.schemaNameCore     = schemaNameFace;

    return params;
}

DbEngineParameters DbEngineParameters::similarityParameters() const
{
    DbEngineParameters params = *this;
    params.databaseNameCore   = databaseNameSimilarity;
    params.schemaNameCore     = schemaNameSimilarity;

    return params;
}

DbEngineParameters DbEngineParameters::parametersForSQLite(const QString& databaseFile)
{
    // only the database name is needed

    DbEngineParameters params(QLatin1String("QSQLITE"), databaseFile);
    params.setCoreDatabasePath(databaseFile);
    params.setThumbsDatabasePath(params.getCoreDatabaseNameOrDir());
    params.setFaceDatabasePath(params.getCoreDatabaseNameOrDir());
    params.setSimilarityDatabasePath(params.getCoreDatabaseNameOrDir());

    return params;
}

DbEngineParameters DbEngineParameters::parametersForSQLiteDefaultFile(const QString& directory)
{
    return parametersForSQLite(QDir::cleanPath(directory + QLatin1Char('/') + QLatin1String(digikam4db)));
}

} // namespace Digikam
