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

DbEngineParameters::DbEngineParameters(const QString& _type,
                                       const QString& _databaseNameCore,
                                       const QString& _connectOptions,
                                       const QString& _hostName,
                                       int            _port,
                                       bool           _walMode,
                                       bool           _internalServer,
                                       const QString& _userName,
                                       const QString& _password,
                                       const QString& _databaseNameThumbnails,
                                       const QString& _databaseNameFace,
                                       const QString& _databaseNameSimilarity,
                                       const QString& _internalServerDBPath,
                                       const QString& _internalServerMariaDBInitCmd,
                                       const QString& _internalServerMariaDBAdminCmd,
                                       const QString& _internalServerMariaDBServerCmd,
                                       const QString& _internalServerMariaDBUpgradeCmd)
    : databaseType                  (_type),
      databaseNameCore              (_databaseNameCore),
      connectOptions                (_connectOptions),
      hostName                      (_hostName),
      port                          (_port),
      walMode                       (_walMode),
      internalServer                (_internalServer),
      userName                      (_userName),
      password                      (_password),
      databaseNameThumbnails        (_databaseNameThumbnails),
      databaseNameFace              (_databaseNameFace),
      databaseNameSimilarity        (_databaseNameSimilarity),
      internalServerDBPath          (_internalServerDBPath),
      internalServerMariaDBInitCmd    (_internalServerMariaDBInitCmd),
      internalServerMariaDBAdminCmd   (_internalServerMariaDBAdminCmd),
      internalServerMariaDBServerCmd  (_internalServerMariaDBServerCmd),
      internalServerMariaDBUpgradeCmd (_internalServerMariaDBUpgradeCmd)
{
}

bool DbEngineParameters::operator==(const DbEngineParameters& other) const
{
    return (
            (databaseType                  == other.databaseType)                  &&
            (databaseNameCore              == other.databaseNameCore)              &&
            (databaseNameThumbnails        == other.databaseNameThumbnails)        &&
            (databaseNameFace              == other.databaseNameFace)              &&
            (databaseNameSimilarity        == other.databaseNameSimilarity)        &&
            (schemaNameCore                == other.schemaNameCore)                &&
            (schemaNameThumbnails          == other.schemaNameThumbnails)          &&
            (schemaNameFace                == other.schemaNameFace)                &&
            (schemaNameSimilarity          == other.schemaNameSimilarity)          &&
            (connectOptions                == other.connectOptions)                &&
            (hostName                      == other.hostName)                      &&
            (port                          == other.port)                          &&
            (walMode                       == other.walMode)                       &&
            (internalServer                == other.internalServer)                &&
            (internalServerDBPath          == other.internalServerDBPath)          &&
            (internalServerMariaDBInitCmd    == other.internalServerMariaDBInitCmd)    &&
            (internalServerMariaDBAdminCmd   == other.internalServerMariaDBAdminCmd)   &&
            (internalServerMariaDBServerCmd  == other.internalServerMariaDBServerCmd)  &&
            (internalServerMariaDBUpgradeCmd == other.internalServerMariaDBUpgradeCmd) &&
            (userName                      == other.userName)                      &&
            (password                      == other.password)
           );
}

bool DbEngineParameters::operator!=(const DbEngineParameters& other) const
{
    return (!operator == (other));
}

bool DbEngineParameters::isValid() const
{
    if (isSQLite())
    {
        return !databaseNameCore.isEmpty();
    }

    if (isPostgreSQL())
    {
        // For PostgreSQL, a server connection must be identifiable: a host
        // name, or a libpq connect string with all the details. The database
        // name defaults to the user name inside libpq, and empty schema
        // names are normalized to "public" while reading from the config,
        // so neither needs an extra check here.

        return (!hostName.isEmpty() || !connectOptions.isEmpty());
    }

    return false;
}

bool DbEngineParameters::isSQLite() const
{
    return (databaseType == QLatin1String("QSQLITE"));
}

bool DbEngineParameters::isMariaDB() const
{
    return (databaseType == QLatin1String("QMYSQL"));
}

bool DbEngineParameters::isPostgreSQL() const
{
    return (databaseType == QLatin1String("QPSQL"));
}

QString DbEngineParameters::SQLiteDatabaseType()
{
    return QLatin1String("QSQLITE");
}

QString DbEngineParameters::MariaDBDatabaseType()
{
    return QLatin1String("QMYSQL");
}

QString DbEngineParameters::PostgreSQLDatabaseType()
{
    return QLatin1String("QPSQL");
}

QString DbEngineParameters::SQLiteDatabaseFile() const
{
    if (isSQLite())
    {
        return databaseNameCore;
    }

    return QString();
}

QByteArray DbEngineParameters::hash() const
{
    QCryptographicHash md5(QCryptographicHash::Md5);

    md5.addData(databaseType.toUtf8());
    md5.addData(databaseNameCore.toUtf8());
    md5.addData(databaseNameThumbnails.toUtf8());
    md5.addData(databaseNameFace.toUtf8());
    md5.addData(databaseNameSimilarity.toUtf8());
    md5.addData(schemaNameCore.toUtf8());
    md5.addData(schemaNameThumbnails.toUtf8());
    md5.addData(schemaNameFace.toUtf8());
    md5.addData(schemaNameSimilarity.toUtf8());
    md5.addData(connectOptions.toUtf8());
    md5.addData(hostName.toUtf8());
    md5.addData(QByteArrayView(reinterpret_cast<const char*>(&port), sizeof(int)));
    md5.addData(userName.toUtf8());
    md5.addData(password.toUtf8());
    md5.addData(QByteArrayView(reinterpret_cast<const char*>(&internalServer), sizeof(bool)));
    md5.addData(internalServerDBPath.toUtf8());

    return md5.result().toHex();
}

// --------------------------------

QDebug operator<<(QDebug dbg, const DbEngineParameters& p)
{
    dbg.nospace() << "Database Parameters:"                                                                    << Qt::endl;
    dbg.nospace() << "   Type:                        " << p.databaseType                                      << Qt::endl;
    dbg.nospace() << "   DB Core Name:                " << p.databaseNameCore                                  << Qt::endl;
    dbg.nospace() << "   DB Thumbs Name:              " << p.databaseNameThumbnails                            << Qt::endl;
    dbg.nospace() << "   DB Face Name:                " << p.databaseNameFace                                  << Qt::endl;
    dbg.nospace() << "   DB Similarity Name:          " << p.databaseNameSimilarity                            << Qt::endl;
    dbg.nospace() << "   Connect Options:             " << p.connectOptions                                    << Qt::endl;
    dbg.nospace() << "   Host Name:                   " << p.hostName                                          << Qt::endl;
    dbg.nospace() << "   Host Port:                   " << p.port                                              << Qt::endl;
    dbg.nospace() << "   WAL Mode:                    " << p.walMode                                           << Qt::endl;
    dbg.nospace() << "   Internal Server:             " << p.internalServer                                    << Qt::endl;
    dbg.nospace() << "   Internal Server Path:        " << p.internalServerDBPath                              << Qt::endl;
    dbg.nospace() << "   Internal Server Init Cmd:    " << p.internalServerMariaDBInitCmd                        << Qt::endl;
    dbg.nospace() << "   Internal Server Admin Cmd:   " << p.internalServerMariaDBAdminCmd                       << Qt::endl;
    dbg.nospace() << "   Internal Server Program Cmd: " << p.internalServerMariaDBServerCmd                      << Qt::endl;
    dbg.nospace() << "   Internal Server Upgrade Cmd: " << p.internalServerMariaDBUpgradeCmd                     << Qt::endl;
    dbg.nospace() << "   Username:                    " << p.userName                                          << Qt::endl;
    dbg.nospace() << "   Password:                    " << QString().fill(QLatin1Char('X'), p.password.size()) << Qt::endl;

    return dbg.space();
}

} // namespace Digikam
