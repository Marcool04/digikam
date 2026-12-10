/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2002-16-10
 * Description : main digiKam interface implementation - Configure
 *
 * SPDX-FileCopyrightText: 2002-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "digikamapp_p.h"

namespace Digikam
{

bool DigikamApp::setup()
{
    return Setup::execDialog(this, Setup::LastPageUsed);
}

bool DigikamApp::setupICC()
{
    return Setup::execSinglePage(this, Setup::ICCPage);
}

void DigikamApp::slotSetup()
{
    setup();
}

void DigikamApp::slotSetupChanged()
{
    // raw loading options might have changed

    LoadingCacheInterface::cleanCache();

    // TODO: clear history when location changed
/*
    if (ApplicationSettings::instance()->getAlbumLibraryPath() != AlbumManager::instance()->getLibraryPath())
    {
        d->view->clearHistory();
    }
*/
    const DbEngineParameters prm = ApplicationSettings::instance()->getDbEngineParameters();

    if (!AlbumManager::instance()->databaseEqual(prm))
    {
        AlbumManager::instance()->changeDatabase(ApplicationSettings::instance()->getDbEngineParameters());
    }

    if (ApplicationSettings::instance()->getShowFolderTreeViewItemsCount())
    {
        AlbumManager::instance()->prepareItemCounts();
    }

    // Load full-screen options

    KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName());
    readFullScreenSettings(group);

    d->view->applySettings();

    AlbumThumbnailLoader::instance()->setThumbnailSize(ApplicationSettings::instance()->getTreeViewIconSize(),
                                                       ApplicationSettings::instance()->getTreeViewFaceSize());

    if (LightTableWindow::lightTableWindowCreated())
    {
        LightTableWindow::lightTableWindow()->applySettings();
    }

    if (SurveyWindow::surveyWindowCreated())
    {
        SurveyWindow::surveyWindow()->applySettings();
    }

    if (QueueMgrWindow::queueManagerWindowCreated())
    {
        QueueMgrWindow::queueManagerWindow()->applySettings();
    }

    d->config->sync();
}

void DigikamApp::slotEditKeys()
{
    editKeyboardShortcuts();
}

void DigikamApp::slotThemeChanged()
{
    ApplicationSettings* const settings = ApplicationSettings::instance();

    // Persist the color scheme id, not the display name: the id is stable
    // between sessions and languages, and an empty id means "follow the
    // system color scheme".

    QString themeId                     = ThemeManager::instance()->currentThemeId();

    // The palette darkness can change while the scheme id stays the same:
    // when the system color scheme is followed, this slot is also called
    // when the OS switches between light and dark. syncIconTheme() is a
    // no-op when the icon theme does not need to change.

    if (qApp->activeWindow())
    {
        syncIconTheme();
    }

    settings->setCurrentTheme(themeId);
}

void DigikamApp::syncIconTheme()
{
    // The icon theme follows the color scheme darkness. This is a no-op
    // when no icon theme is bundled with digiKam: in this case the desktop
    // manages the icon theme.

    DXmlGuiWindow::applyIconTheme(ThemeManager::instance()->currentPaletteIsDark());
}

} // namespace Digikam
