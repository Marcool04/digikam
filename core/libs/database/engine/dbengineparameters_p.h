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

#pragma once

// Local includes

#include "dbengineparameters.h"

// Qt includes

#include <QDir>
#include <QUrlQuery>
#include <QFile>
#include <QCryptographicHash>
#include <QStandardPaths>

// KDE includes

#include <kconfiggroup.h>
#include <ksharedconfig.h>

// Local includes

#include "digikam_config.h"
#include "digikam_debug.h"
#include "o0simplecrypt.h"      // For password encrypt

namespace
{

static const QLatin1String configGroupDatabase                          ("Database Settings");
static const QLatin1String configInternalDatabaseServer                 ("Internal Database Server");
static const QLatin1String configInternalDatabaseServerPath             ("Internal Database Server Path");
static const QLatin1String configInternalDatabaseServerUseMariaDB       ("Internal Database Server Use MariaDB");
static const QLatin1String configInternalDatabaseServerMariaDBInitCmd   ("Internal Database Server Mysql Init Command");
static const QLatin1String configInternalDatabaseServerMariaDBAdminCmd  ("Internal Database Server Mysql Admin Command");
static const QLatin1String configInternalDatabaseServerMariaDBServerCmd ("Internal Database Server Mysql Server Command");
static const QLatin1String configInternalDatabaseServerMariaDBUpgradeCmd("Internal Database Server Mysql Upgrade Command");
static const QLatin1String configDatabaseType                           ("Database Type");
static const QLatin1String configDatabaseName                           ("Database Name");              ///< For Sqlite the DB file path, for MariaDB the DB name
static const QLatin1String configDatabaseNameThumbnails                 ("Database Name Thumbnails");   ///< For Sqlite the DB file path, for MariaDB the DB name
static const QLatin1String configDatabaseNameFace                       ("Database Name Face");         ///< For Sqlite the DB file path, for MariaDB the DB name
static const QLatin1String configDatabaseNameSimilarity                 ("Database Name Similarity");   ///< For Sqlite the DB file path, for MariaDB the DB name
static const QLatin1String configDatabaseHostName                       ("Database Hostname");
static const QLatin1String configDatabasePort                           ("Database Port");
static const QLatin1String configDatabaseUsername                       ("Database Username");
static const QLatin1String configDatabasePassword                       ("Database Password");          ///< For compatbilitity. Use encrypted version instead.
static const QLatin1String configDatabaseEncryptedPassword              ("Database Encrypted Password");
static const QLatin1String configDatabaseConnectOptions                 ("Database Connectoptions");
static const QLatin1String configDatabaseWALMode                        ("Database WAL Mode");
static const QLatin1String configDatabaseSchemaCore                     ("Database Schema Core");
static const QLatin1String configDatabaseSchemaThumbnails               ("Database Schema Thumbnails");
static const QLatin1String configDatabaseSchemaFace                     ("Database Schema Face");
static const QLatin1String configDatabaseSchemaSimilarity               ("Database Schema Similarity");

/// Legacy for older versions.
static const QLatin1String configDatabaseFilePathEntry                  ("Database File Path");
static const QLatin1String configAlbumPathEntry                         ("Album Path");
/// Sqlite DB file names
static const QLatin1String digikam4db                                   ("digikam4.db");
static const QLatin1String thumbnails_digikamdb                         ("thumbnails-digikam.db");
static const QLatin1String face_digikamdb                               ("recognition.db");
static const QLatin1String similarity_digikamdb                         ("similarity.db");

}

namespace Digikam
{

} // namespace Digikam
