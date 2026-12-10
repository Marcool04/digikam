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

QString DbEngineParameters::serverPrivatePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                                            QLatin1String("/digikam/");
}

void DbEngineParameters::setInternalServerPath(const QString& path)
{
    internalServerDBPath = path;
}

QString DbEngineParameters::internalServerPath() const
{
    QFileInfo fileInfo(internalServerDBPath);

    return QDir::cleanPath(fileInfo.filePath());
}

QString DbEngineParameters::defaultMariaDBInitCmd()      // For Linux, Windows and OSX
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group        = config->group(configGroupDatabase);

    if (group.readEntry(configInternalDatabaseServerUseMariaDB, true))
    {
        return QLatin1String("mariadb-install-db");
    }

    return QLatin1String("mysql_install_db");
}

QString DbEngineParameters::defaultMariaDBAdminCmd()     // For Linux, Windows and OSX
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group        = config->group(configGroupDatabase);

    if (group.readEntry(configInternalDatabaseServerUseMariaDB, true))
    {
        return QLatin1String("mariadb-admin");
    }

    return QLatin1String("mysqladmin");
}

QString DbEngineParameters::defaultMariaDBServerCmd()    // For Linux, Windows and OSX
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group        = config->group(configGroupDatabase);

    if (group.readEntry(configInternalDatabaseServerUseMariaDB, true))
    {
        return QLatin1String("mariadbd");
    }

    return QLatin1String("mysqld");
}

QString DbEngineParameters::defaultMariaDBUpgradeCmd()   // For Linux, Windows and OSX
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group        = config->group(configGroupDatabase);

    if (group.readEntry(configInternalDatabaseServerUseMariaDB, true))
    {
        return QLatin1String("mariadb-upgrade");
    }

    return QLatin1String("mysql_upgrade");
}

} // namespace Digikam
