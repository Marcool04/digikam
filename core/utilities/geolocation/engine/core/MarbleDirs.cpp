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

#include "MarbleDirs.h"

// Qt includes

#include <QFile>
#include <QCoreApplication>
#include <QLibraryInfo>
#include <QStandardPaths>

// Local includes

#include "digikam_debug.h"

namespace Marble
{

namespace
{

// Shared by pluginEntryList() and pluginPath(): names listed by one must resolve in the other.

QStringList marblePluginDirs()
{
    QStringList dirs;
    const QByteArray dkenv = qgetenv("DK_PLUGIN_PATH");

    if (dkenv.isEmpty())
    {
        dirs << MarbleDirs::pluginLocalPath()
             << MarbleDirs::pluginSystemPath();
    }
    else
    {
        const auto pathList = QString::fromUtf8(dkenv).split(QLatin1Char(';'),
                                                             Qt::SkipEmptyParts);

        for (const QString& pth : pathList)
        {
            dirs << pth + QDir::separator() + QLatin1String("marble");
        }
    }

    return dirs;
}

} // namespace

QString MarbleDirs::path(const QString& relativePath)
{
    QString localpath  = localPath()       +
                         QDir::separator() +
                         relativePath;   // local path
    QString systempath = systemPath()      +
                         QDir::separator() +
                         relativePath;   // system path
    QString fullpath   = systempath;

    if (QFile::exists(localpath))
    {
        fullpath = localpath;
    }

    return QDir(fullpath).canonicalPath();
}

QString MarbleDirs::pluginPath(const QString& relativePath)
{
    const QStringList dirs = marblePluginDirs();

    for (const QString& dir : dirs)
    {
        const QString fullpath = dir + QDir::separator() + relativePath;

        if (QFile::exists(fullpath))
        {
            return QDir(fullpath).canonicalPath();
        }
    }

    return QString();
}

QStringList MarbleDirs::entryList(const QString& relativePath, QDir::Filters filters)
{
    QStringList filesLocal  = QDir(MarbleDirs::localPath()  +
                                   QDir::separator()             +
                                   relativePath).entryList(filters);
    QStringList filesSystem = QDir(MarbleDirs::systemPath() +
                                   QDir::separator()             +
                                   relativePath).entryList(filters);
    QStringList allFiles(filesLocal);
    allFiles << filesSystem;

    // remove duplicate entries

    allFiles.sort();

    for (int i = 1 ; i < allFiles.size() ; ++i)
    {
        if (allFiles.at(i) == allFiles.at(i - 1))
        {
            allFiles.removeAt(i);
            --i;
        }
    }

    return allFiles;
}

QStringList MarbleDirs::pluginEntryList(const QString& relativePath, QDir::Filters filters)
{
    QStringList allFiles;

    if (!qEnvironmentVariableIsEmpty("DK_PLUGIN_PATH"))
    {
        qCWarning(DIGIKAM_GEOENGINE_LOG) << "DK_PLUGIN_PATH env.variable detected. "
                                         "We will use it to load Geolocation plugin...";
    }

    const QStringList pluginDirs = marblePluginDirs();

    for (const QString& dir : pluginDirs)
    {
        allFiles << QDir(dir + QDir::separator() + relativePath).entryList(filters);
    }

    // remove duplicate entries

    allFiles.sort();

    for (int i = 1 ; i < allFiles.size() ; ++i)
    {
        if (allFiles.at(i) == allFiles.at(i - 1))
        {
            allFiles.removeAt(i);
            --i;
        }
    }

    return allFiles;
}

QString MarbleDirs::systemPath()
{
    QString path = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                          QLatin1String("digikam/marble"),
                                          QStandardPaths::LocateDirectory);

    return path;
}

QString MarbleDirs::localPath()
{
    return (
               QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
               QLatin1String("/digikam/marble_data")
           );
}

QString MarbleDirs::pluginLocalPath()
{
    return (
               QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
               QLatin1String("/digikam/marble_plugins")
           );
}

QString MarbleDirs::pluginSystemPath()
{
    return (
               QLibraryInfo::path(QLibraryInfo::PluginsPath) +
               QLatin1String("/digikam/marble")
           );
}

void MarbleDirs::debug()
{
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "=== MarbleDirs: ===";
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "Local Path        :" << localPath();
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "Plugin Local Path :" << pluginLocalPath();
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "System Path       :" << systemPath();
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "Plugin System Path:" << pluginSystemPath();
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "Plugin Dirs       :" << marblePluginDirs();
    qCDebug(DIGIKAM_GEOENGINE_LOG) << "===================";
}

} // namespace Marble
