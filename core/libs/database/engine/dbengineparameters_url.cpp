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

DbEngineParameters::DbEngineParameters(const QUrl& url)
    : databaseType          (QUrlQuery(url).queryItemValue(QLatin1String("databaseType"))),
      databaseNameCore      (QUrlQuery(url).queryItemValue(QLatin1String("databaseNameCore"))),
      connectOptions        (QUrlQuery(url).queryItemValue(QLatin1String("connectOptions"))),
      hostName              (QUrlQuery(url).queryItemValue(QLatin1String("hostName"))),
      port                  (-1),
      walMode               (false),
      internalServer        (false),
      databaseNameThumbnails(QUrlQuery(url).queryItemValue(QLatin1String("databaseNameThumbnails"))),
      databaseNameFace      (QUrlQuery(url).queryItemValue(QLatin1String("databaseNameFace"))),
      databaseNameSimilarity(QUrlQuery(url).queryItemValue(QLatin1String("databaseNameSimilarity"))),
      schemaNameCore        (QUrlQuery(url).queryItemValue(QLatin1String("schemaNameCore"))),
      schemaNameThumbnails  (QUrlQuery(url).queryItemValue(QLatin1String("schemaNameThumbnails"))),
      schemaNameFace        (QUrlQuery(url).queryItemValue(QLatin1String("schemaNameFace"))),
      schemaNameSimilarity  (QUrlQuery(url).queryItemValue(QLatin1String("schemaNameSimilarity")))
{
    QString queryPort    = QUrlQuery(url).queryItemValue(QLatin1String("port"));

    if (!queryPort.isNull())
    {
        port = queryPort.toInt();
    }

    QString queryWalMode = QUrlQuery(url).queryItemValue(QLatin1String("walMode"));

    if (!queryWalMode.isNull())
    {
        walMode = (queryWalMode == QLatin1String("true"));
    }

#if defined(HAVE_MARIADBSUPPORT) && defined(HAVE_INTERNALMARIADB)

    QString queryServer  = QUrlQuery(url).queryItemValue(QLatin1String("internalServer"));

    if (!queryServer.isNull())
    {
        internalServer = (queryServer == QLatin1String("true"));
    }

    queryServer          = QUrlQuery(url).queryItemValue(QLatin1String("internalServerPath"));

    if (!queryServer.isNull())
    {
        internalServerDBPath = QUrlQuery(url).queryItemValue(QLatin1String("internalServerPath"));
    }
    else
    {
        internalServerDBPath = serverPrivatePath();
    }

    internalServerMariaDBInitCmd    = QUrlQuery(url).queryItemValue(QLatin1String("internalServerMariaDBInitCmd"));
    internalServerMariaDBAdminCmd   = QUrlQuery(url).queryItemValue(QLatin1String("internalServerMariaDBAdminCmd"));
    internalServerMariaDBServerCmd  = QUrlQuery(url).queryItemValue(QLatin1String("internalServerMariaDBServerCmd"));
    internalServerMariaDBUpgradeCmd = QUrlQuery(url).queryItemValue(QLatin1String("internalServerMariaDBUpgradeCmd"));

#else

    internalServer = false;

#endif

    userName       = QUrlQuery(url).queryItemValue(QLatin1String("userName"));
    password       = QUrlQuery(url).queryItemValue(QLatin1String("password"));
}

void DbEngineParameters::insertInUrl(QUrl& url) const
{
    removeFromUrl(url);

    QUrlQuery q(url);
    q.addQueryItem(QLatin1String("databaseType"),           databaseType);
    q.addQueryItem(QLatin1String("databaseNameCore"),       databaseNameCore);
    q.addQueryItem(QLatin1String("databaseNameThumbnails"), databaseNameThumbnails);
    q.addQueryItem(QLatin1String("databaseNameFace"),       databaseNameFace);
    q.addQueryItem(QLatin1String("databaseNameSimilarity"), databaseNameSimilarity);
    q.addQueryItem(QLatin1String("schemaNameCore"),         schemaNameCore);
    q.addQueryItem(QLatin1String("schemaNameThumbnails"),   schemaNameThumbnails);
    q.addQueryItem(QLatin1String("schemaNameFace"),         schemaNameFace);
    q.addQueryItem(QLatin1String("schemaNameSimilarity"),   schemaNameSimilarity);

    if (!connectOptions.isNull())
    {
        q.addQueryItem(QLatin1String("connectOptions"), connectOptions);
    }

    if (!hostName.isNull())
    {
        q.addQueryItem(QLatin1String("hostName"), hostName);
    }

    if (port != -1)
    {
        q.addQueryItem(QLatin1String("port"), QString::number(port));
    }

    if (walMode)
    {
        q.addQueryItem(QLatin1String("walMode"), QLatin1String("true"));
    }

    if (internalServer)
    {
        q.addQueryItem(QLatin1String("internalServer"),                QLatin1String("true"));
        q.addQueryItem(QLatin1String("internalServerPath"),            internalServerDBPath);
        q.addQueryItem(QLatin1String("internalServerMariaDBInitCmd"),    internalServerMariaDBInitCmd);
        q.addQueryItem(QLatin1String("internalServerMariaDBAdminCmd"),   internalServerMariaDBAdminCmd);
        q.addQueryItem(QLatin1String("internalServerMariaDBServerCmd"),  internalServerMariaDBServerCmd);
        q.addQueryItem(QLatin1String("internalServerMariaDBUpgradeCmd"), internalServerMariaDBUpgradeCmd);
    }

    if (!userName.isNull())
    {
        q.addQueryItem(QLatin1String("userName"), userName);
    }

    if (!password.isNull())
    {
        q.addQueryItem(QLatin1String("password"), password);
    }

    url.setQuery(q);
}

void DbEngineParameters::removeFromUrl(QUrl& url)
{
    QUrlQuery q(url);

    q.removeQueryItem(QLatin1String("databaseType"));
    q.removeQueryItem(QLatin1String("databaseNameCore"));
    q.removeQueryItem(QLatin1String("databaseNameThumbnails"));
    q.removeQueryItem(QLatin1String("databaseNameFace"));
    q.removeQueryItem(QLatin1String("databaseNameSimilarity"));
    q.removeQueryItem(QLatin1String("schemaNameCore"));
    q.removeQueryItem(QLatin1String("schemaNameThumbnails"));
    q.removeQueryItem(QLatin1String("schemaNameFace"));
    q.removeQueryItem(QLatin1String("schemaNameSimilarity"));
    q.removeQueryItem(QLatin1String("connectOptions"));
    q.removeQueryItem(QLatin1String("hostName"));
    q.removeQueryItem(QLatin1String("port"));
    q.removeQueryItem(QLatin1String("walMode"));
    q.removeQueryItem(QLatin1String("internalServer"));
    q.removeQueryItem(QLatin1String("internalServerPath"));
    q.removeQueryItem(QLatin1String("internalServerMariaDBInitCmd"));
    q.removeQueryItem(QLatin1String("internalServerMariaDBAdminCmd"));
    q.removeQueryItem(QLatin1String("internalServerMariaDBServerCmd"));
    q.removeQueryItem(QLatin1String("internalServerMariaDBUpgradeCmd"));
    q.removeQueryItem(QLatin1String("userName"));
    q.removeQueryItem(QLatin1String("password"));

    url.setQuery(q);
}

} // namespace Digikam
