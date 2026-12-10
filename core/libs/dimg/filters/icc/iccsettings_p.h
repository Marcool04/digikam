/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2009-08-09
 * Description : central place for ICC settings - Private header.
 *
 * SPDX-FileCopyrightText: 2005-2006 by F.J. Cruz <fj dot cruz at supercable dot es>
 * SPDX-FileCopyrightText: 2005-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2009-2011 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

#include "iccsettings.h"
#include "digikam_config.h"

// C++ / Qt includes

#include <optional>

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPointer>
#include <QWidget>
#include <QWindow>
#include <QDir>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>

#ifdef HAVE_DBUS
#   include <QDBusConnection>
#   include <QDBusConnectionInterface>
#   include <QDBusInterface>
#endif

// KDE includes

#include <kconfiggroup.h>
#include <ksharedconfig.h>

// Local includes

#include "digikam_debug.h"
#include "iccprofile.h"
#include "icctransform.h"

namespace Digikam
{

class Q_DECL_HIDDEN IccSettings::Private
{
public:

    Private();

    /**
     * Method to scan profile from the disk.
     */
    QList<IccProfile>    scanDirectories(const QStringList& dirs);
    void                 scanDirectory(const QString& path, const QStringList& filter, QList<IccProfile>* const profiles);

    /**
     * @return the desktop profile used to render the @param widget on screen.
     *         This method deleagte the job to the right method adapted to the window backend.
     */
    IccProfile           profileFromDesktop(QWidget* const widget);


    /**
     * @brief detects whether the active Wayland compositor advertises
     *        wp_color_manager_v1 and therefore handles surface color management.
     */
    bool                 hasWaylandColorManagerProtocol() const;
    bool                 isCompositorColorManaged();

    /**
     * @brief delegate method to populate the monitor color @param profile for the screen @param screen
     *        (index @param screenNumber) managed by the Wayland backend via the colord D-Bus fallback
     *        when the compositor does not advertise wp_color_manager_v1.
     */
    bool                 profileFromWayland(QScreen* const screen, int screenNumber, IccProfile& profile);

    /**
     * @brief delegate method to populate the monitor color @param profile for the screen number @param screenNumber
     *        managed by the X11 backend.
     */
    bool                 profileFromX11(QScreen* const screen, int screenNumber, IccProfile& profile);

    /**
     * @brief delegate method to populate the monitor color @param profile for the screen number @param screenNumber
     *        managed by the Windows backend.
     */
    bool                 profileFromWindows(QScreen* const screen, int screenNumber, IccProfile& profile);

#ifdef Q_OS_DARWIN

    /**
     * @brief delegate method to populate the monitor color @param profile for the screen number @param screenNumber
     *        managed by the macOS backend.
     */
    bool                 profileFromMacos(QScreen* const screen, int screenNumber, IccProfile& profile);

#endif

    /**
     * Methods to manage the configuration file.
     */
    ICCSettingsContainer readFromConfig()               const;
    void                 writeToConfig()                const;
    void                 writeManagedViewToConfig()     const;
    void                 writeManagedPreviewsToConfig() const;

public:

    ICCSettingsContainer   settings;            ///< The color profiles configuration container.
    QMutex                 mutex;               ///< Access protection to the @param settings container.

    QList<IccProfile>      profiles;            ///< List of all profiles available from disk.

    QHash<int, IccProfile> screenProfiles;          ///< Hash-table of Color Profile by screen ID populated by @method profileFromWindowSystem().

    std::optional<bool>    compositorColorManaged;  ///< Cached flag indicating whether Wayland compositor manages surface colors.

    const QString          configGroup;             ///< The configuration group used to store the settings on disk.

    int                    dirDepth      = 0;       ///< Depth of the current directory for searching for profiles.
};

} // namespace Digikam
