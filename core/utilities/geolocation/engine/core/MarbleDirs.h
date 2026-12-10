/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2023-05-15
 * Description : geolocation engine based on Marble.
 *               (c) 2007-2022 Marble Team
 *               https://invent.kde.org/education/marble/-/raw/master/data/credits_authors.html
 *
 * SPDX-FileCopyrightText: 2023-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QDir>
#include <QString>
#include <QStringList>

// Local includes

#include "digikam_export.h"

namespace Marble
{

/**
 * @short A class that manages data look-up for Marble.
 *
 * The class basically does for Marble what KStandardDirs did for KDE4.
 * Given that the MarbleWidget is a Qt6-only library and given that it
 * comes with its own model and data we need this class.
 *
 * The class needs to respect the requirements of the different platforms,
 * so to avoid very different implementations for each platform we specify
 * how data should get looked up:
 *
 * Generally there are two places of which Marble will draw its data from:
 *
 * "localPath" and "systemPath".
 *
 * look-up of the data should happen in the localPath first.
 * Only if the look-up in the localPath failed then MarbleDirs should
 * look up the data in the systemPath.
 *
 * localPath:
 * The place for localPath should match space that is fully accessible to
 * the user. On Unix-like platforms this matches
 * QDir::homePath() + "/.marble/data"
 *
 * systemPath:
 * Ideally the systemPath should match the place where cmake installed the
 * data for marble. However this doesn't work for all platforms:
 *
 * - For Linux and Mac non-bundle deployment the location can be
 *   chosen using the cmake MARBLE_DATA_PATH option at compile time.
 * - For Mac bundle deployment the location inside the bundle gets
 *   chosen as the default location.
 * - For Windows a path relative to the application binary can be chosen
 *   as this should usually work without problems.
 *
 */

class DIGIKAM_EXPORT MarbleDirs
{
public:

    MarbleDirs() = default;

    static QString path(const QString& relativePath);
    static QString pluginPath(const QString& relativePath);

    static QStringList entryList(const QString& relativePath, QDir::Filters filters = QDir::NoFilter);
    static QStringList pluginEntryList(const QString& relativePath, QDir::Filters filters = QDir::NoFilter);

    static QString systemPath();
    static QString pluginSystemPath();

    static QString localPath();
    static QString pluginLocalPath();

    static void debug();

private:

    Q_DISABLE_COPY(MarbleDirs)
};

} // namespace Marble
