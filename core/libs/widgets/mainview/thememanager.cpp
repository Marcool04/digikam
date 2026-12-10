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

#include "thememanager.h"

// Qt includes

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QAbstractItemModel>
#include <QColor>
#include <QIcon>
#include <QMenu>
#include <QModelIndex>
#include <QPalette>
#include <QPointer>
#include <QStringList>
#include <QStyleHints>
#include <QVariant>

// KDE includes

#include <kactioncollection.h>
#include <kcolorschememanager.h>
#include <kcolorschememodel.h>
#include <klocalizedstring.h>

// Local includes

#include "digikam_debug.h"
#include "dxmlguiwindow.h"

namespace Digikam
{

/**
 * The ids of the color schemes shipped by digiKam, as listed by
 * KColorSchemeModel (the base names of the .colors files installed from
 * core/data/colorschemes, also embedded in libdigikamcore as a Qt resource).
 *
 * NOTE: this list can be generated at build time by CMake from the files
 * in core/data/colorschemes to avoid manual maintenance.
 */
static QStringList digikamSchemeIds()
{
    return
    {
        QLatin1String("blackbody"),
        QLatin1String("colorcontrast"),
        QLatin1String("darkroom"),
        QLatin1String("fusiongray"),
        QLatin1String("graycard"),
        QLatin1String("highkey"),
        QLatin1String("lowkey"),
        QLatin1String("shadeofgray"),
        QLatin1String("sunsetcolor"),
        QLatin1String("whitebalance")
    };
}

// ---------------------------------------------------------------

class Q_DECL_HIDDEN ThemeManager::Private
{
public:

    Private() = default;

public:

    QPointer<QMenu>        themeMenuAction      = nullptr;
    QPointer<QActionGroup> themeMenuActionGroup = nullptr;
    QPointer<QMenu>        moreThemesMenu       = nullptr;

    /**
     * Id of the active scheme, as listed by KColorSchemeModel::IdRole.
     * An empty id means "follow the system color scheme".
     */
    QString                currentSchemeId;
};

// ---------------------------------------------------------------

class Q_DECL_HIDDEN ThemeManagerCreator
{
public:

    ThemeManager object;
};

Q_GLOBAL_STATIC(ThemeManagerCreator, creator)

// ---------------------------------------------------------------

ThemeManager::ThemeManager()
    : QObject(),
      d      (new Private)
{
    // The scheme id is persisted by the application itself in digikamrc /
    // showfotorc through ApplicationSettings. Disable the manager autosave
    // (which would write to kdeglobals) to keep a single source of truth.

    KColorSchemeManager::instance()->setAutosaveChanges(false);

    // When the OS switches light/dark (macOS automatic, Windows, portal)
    // and the user selected "follow the system", Qt re-applies the system
    // palette by itself: just notify the application to re-render and
    // re-sync the icon theme.

    connect(qApp->styleHints(), &QStyleHints::colorSchemeChanged,
            this, &ThemeManager::slotSystemColorSchemeChanged);
}

ThemeManager::~ThemeManager()
{
    delete d;
}

ThemeManager* ThemeManager::instance()
{
    return &creator->object;
}

QString ThemeManager::defaultThemeName() const
{
    return i18nc("default theme name", "Default");
}

QString ThemeManager::currentThemeId() const
{
    return d->currentSchemeId;
}

QString ThemeManager::currentThemeName() const
{
    if (d->currentSchemeId.isEmpty())
    {
        return defaultThemeName();
    }

    const QString name = KColorSchemeManager::instance()->activeSchemeName();

    return (name.isEmpty() ? defaultThemeName()
                           : name);
}

bool ThemeManager::currentPaletteIsDark() const
{
    const QColor c = qApp->palette().color(QPalette::Window);

    // HCY luma, Rec. 709 weights.

    return ((c.red()   * 0.2126 +
             c.green() * 0.7152 +
             c.blue()  * 0.0722)   < 128.0);
}

void ThemeManager::setCurrentTheme(const QString& name)
{
    // Legacy values stored in old digikamrc / showfotorc files.

    if (name.isEmpty() || (name == defaultThemeName()))
    {
        activateScheme(QString());
        return;
    }

    KColorSchemeManager* const mgr = KColorSchemeManager::instance();

    // Try id first (new config), then display name (legacy config).

    QModelIndex idx = mgr->indexForSchemeId(name);

    if (!idx.isValid())
    {
        idx = mgr->indexForScheme(name);
    }

    if (idx.isValid())
    {
        activateScheme(idx.data(KColorSchemeModel::IdRole).toString());

        return;
    }

    qCDebug(DIGIKAM_WIDGETS_LOG)
        << "Color scheme" << name << "not found, following the system scheme instead";

    activateScheme(QString());
}

void ThemeManager::setCurrentThemeId(const QString& id)
{
    activateScheme(id);
}

void ThemeManager::activateScheme(const QString& id)
{
    KColorSchemeManager* const mgr = KColorSchemeManager::instance();

    QString schemeId = id;

    // An unknown or no more installed scheme falls back on the system scheme.

    if (!schemeId.isEmpty() && !mgr->indexForSchemeId(schemeId).isValid())
    {
        qCDebug(DIGIKAM_WIDGETS_LOG)
            << "Color scheme" << schemeId << "not found, following the system scheme instead";

        schemeId.clear();
    }

    // An empty id makes KColorSchemeManager follow the system color scheme.

    mgr->activateSchemeId(schemeId);

    d->currentSchemeId = schemeId;

    qCDebug(DIGIKAM_WIDGETS_LOG) << "Activated color scheme:" << schemeId;

    Q_EMIT signalThemeChanged();
}

void ThemeManager::slotSchemeTriggered(QAction* action)
{
    if (!action)
    {
        return;
    }

    activateScheme(action->data().toString());
}

void ThemeManager::slotSystemColorSchemeChanged()
{
    // Only relevant when following the system: Qt already swapped the
    // palette, notify the application to re-render and re-sync icons.

    if (d->currentSchemeId.isEmpty())
    {
        Q_EMIT signalThemeChanged();
    }
}

void ThemeManager::setThemeMenuAction(QMenu* const action)
{
    d->themeMenuAction = action;
    populateThemeMenu();
}

void ThemeManager::registerThemeActions(DXmlGuiWindow* const win)
{
    if (!win)
    {
        return;
    }

    if (!d->themeMenuAction)
    {
        qCDebug(DIGIKAM_WIDGETS_LOG) << "Cannot register theme actions to" << win->windowTitle();
        return;
    }

    win->actionCollection()->addAction(QLatin1String("theme_menu"), d->themeMenuAction->menuAction());
}

void ThemeManager::populateThemeMenu()
{
    if (!d->themeMenuAction)
    {
        return;
    }

    KColorSchemeManager* const mgr  = KColorSchemeManager::instance();
    QAbstractItemModel* const model = mgr->model();
    const QStringList coreIds       = digikamSchemeIds();
    const QString currentId         = d->currentSchemeId;

    d->themeMenuAction->clear();
    delete d->themeMenuActionGroup;
    delete d->moreThemesMenu;

    d->themeMenuActionGroup = new QActionGroup(d->themeMenuAction);
    d->themeMenuActionGroup->setExclusive(true);

    // Follow the system color scheme.

    QAction* const systemAction = new QAction(i18n("Follow the system color scheme"),
                                              d->themeMenuActionGroup);
    systemAction->setCheckable(true);
    systemAction->setChecked(currentId.isEmpty());
    systemAction->setData(QString());
    d->themeMenuAction->addAction(systemAction);

    d->themeMenuAction->addSeparator();

    // The digiKam schemes are listed first, for fast identification by the users.

    for (const QString& id : coreIds)
    {
        const QModelIndex idx = mgr->indexForSchemeId(id);

        if (!idx.isValid())
        {
            continue;
        }

        QAction* const action = new QAction(idx.data(Qt::DisplayRole).toString(),
                                            d->themeMenuActionGroup);
        action->setIcon(idx.data(Qt::DecorationRole).value<QIcon>());
        action->setCheckable(true);
        action->setChecked(currentId == id);
        action->setData(id);
        d->themeMenuAction->addAction(action);
    }

    // The other schemes available on this machine (KDE, user installed...)
    // are listed in a dedicated sub-menu to not overwhelm the users.

    d->moreThemesMenu = new QMenu(i18n("More themes..."), d->themeMenuAction);

    for (int row = 0 ; row < model->rowCount() ; ++row)
    {
        const QModelIndex idx = model->index(row, 0);
        const QString id       = idx.data(KColorSchemeModel::IdRole).toString();

        // Skip the system entry and the digiKam schemes.

        if (id.isEmpty() || coreIds.contains(id))
        {
            continue;
        }

        QAction* const action = new QAction(idx.data(Qt::DisplayRole).toString(),
                                            d->themeMenuActionGroup);
        action->setIcon(idx.data(Qt::DecorationRole).value<QIcon>());
        action->setCheckable(true);
        action->setChecked(currentId == id);
        action->setData(id);
        d->moreThemesMenu->addAction(action);
    }

    if (!d->moreThemesMenu->isEmpty())
    {
        d->themeMenuAction->addSeparator();
        d->themeMenuAction->addMenu(d->moreThemesMenu);
    }
    else
    {
        delete d->moreThemesMenu;
        d->moreThemesMenu = nullptr;
    }

    connect(d->themeMenuActionGroup, &QActionGroup::triggered,
            this, &ThemeManager::slotSchemeTriggered);
}

void ThemeManager::updateThemeMenu()
{
    // Rebuild the menu (the model may have changed) and re-activate the
    // current scheme: a widget style change resets the application palette.

    populateThemeMenu();
    activateScheme(d->currentSchemeId);
}

} // namespace Digikam

#include "moc_thememanager.cpp"
