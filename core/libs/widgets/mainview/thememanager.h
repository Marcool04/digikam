/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-08-02
 * Description : colors theme manager - KColorSchemeManager facade
 *
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QAction>
#include <QObject>
#include <QPixmap>
#include <QString>

// Local includes

#include "digikam_export.h"

class QMenu;

namespace Digikam
{

class DXmlGuiWindow;

/**
 * Colors theme manager.
 *
 * A facade in front of KColorSchemeManager (KF6::ColorScheme). The historic
 * digiKam theme manager was a Qt4-era backport of the kdelibs4 SchemeManager,
 * which only worked properly on Linux/X11. It is now replaced by the
 * maintained KDE Frameworks implementation:
 *
 * - Theme files are standard KDE .colors files, embedded into
 *   libdigikamcore as a Qt resource at the path scanned by
 *   KColorSchemeModel.
 * - The scheme is activated through KColorSchemeManager, so the palette,
 *   the KDE_COLOR_SCHEME_PATH property for the compositor and the window
 *   titlebar stay synchronized (bugs 477857, 492823).
 * - The widget-style dependent "windowsvista" work-around is gone: the
 *   theme menu no longer depends on the widget style (bugs 529561, 529586,
 *   529675).
 * - An empty scheme id means "follow the system color scheme" (bug 519017).
 * - Requires KF6::ColorScheme >= 6.19 (KColorSchemeManager::activateSchemeId).
 */
class DIGIKAM_EXPORT ThemeManager : public QObject
{
    Q_OBJECT

public:

    ThemeManager();
    ~ThemeManager()                   override;

    static ThemeManager* instance();

    /**
     * Display name of the active scheme, or the "Default" name when the
     * system color scheme is followed. Kept for call-site compatibility.
     */
    QString currentThemeName() const;

    /**
     * Id (KColorSchemeModel::IdRole) of the active scheme.
     * An empty string means "follow the system color scheme".
     */
    QString currentThemeId() const;

    /**
     * Select a scheme by display name or by id. An empty value or the
     * default theme name selects "follow the system". Accepts the legacy
     * values previously stored in digikamrc / showfotorc files
     * ("Default", "DarkRoom", "FusionGray", ...).
     */
    void    setCurrentTheme(const QString& name);

    /**
     * Select a scheme by KColorSchemeModel IdRole.
     * An empty id follows the system color scheme.
     */
    void    setCurrentThemeId(const QString& id);

    QString defaultThemeName() const;

    void    setThemeMenuAction(QMenu* const action);
    void    registerThemeActions(DXmlGuiWindow* const win);

    /**
     * Rebuild the theme menu and re-activate the current scheme. Call after
     * a widget style change: QApplication::setStyle() resets the palette.
     */
    void    updateThemeMenu();

    /**
     * True when the active palette is dark. Used to re-sync the icon theme
     * (breeze vs breeze-dark) when the color scheme changes at run-time.
     */
    bool    currentPaletteIsDark() const;

Q_SIGNALS:

    void signalThemeChanged();

private Q_SLOTS:

    void slotSchemeTriggered(QAction* action);
    void slotSystemColorSchemeChanged();

private:

    void    populateThemeMenu();
    void    activateScheme(const QString& id);

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace Digikam
