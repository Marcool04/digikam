/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-07-18
 * Description : a test for the theme manager
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git dot tumble747 at simplelogin dot com>
 * SPDX-FileCopyrightText: 2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "thememanager_utest.h"

// Qt includes

#include <QAction>
#include <QColor>
#include <QMenu>
#include <QPalette>
#include <QTest>

// KDE includes

#include <kcolorschememanager.h>
#include <kcolorschememodel.h>

// Local includes

#include "thememanager.h"

using namespace Digikam;

QTEST_MAIN(ThemeManagerTest)

ThemeManagerTest::ThemeManagerTest(QObject* const parent)
    : QObject(parent)
{
}

void ThemeManagerTest::testCallsBeforeMenuRegistration()
{
    ThemeManager* const tm = ThemeManager::instance();

    // Every public method must be safe to call before a theme menu
    // has been registered with setThemeMenuAction().

    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());
    QCOMPARE(tm->currentThemeId(), QString());

    tm->setCurrentTheme(QLatin1String("Does Not Exist"));
    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());
    QCOMPARE(tm->currentThemeId(), QString());

    tm->updateThemeMenu();
    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());
    QCOMPARE(tm->currentThemeId(), QString());
}

void ThemeManagerTest::testAfterMenuRegistration()
{
    ThemeManager* const tm = ThemeManager::instance();
    QMenu menu;

    tm->setThemeMenuAction(&menu);

    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());
    QVERIFY(!menu.actions().isEmpty());

    tm->updateThemeMenu();
    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());
}

void ThemeManagerTest::testMenuStructure()
{
    ThemeManager* const tm = ThemeManager::instance();
    QMenu menu;

    tm->setThemeMenuAction(&menu);

    // The first entry follows the system color scheme, and is checked
    // by default. The digiKam schemes are listed next, and the other
    // schemes are hosted in a "More themes..." sub-menu.

    QAction* const first = menu.actions().constFirst();
    QVERIFY(first);
    QVERIFY(first->isCheckable());
    QVERIFY(first->isChecked());
    QVERIFY(first->data().toString().isEmpty());

    for (QAction* const action : menu.actions())
    {
        QVERIFY(action->isCheckable() || action->isSeparator() || action->menu());
    }
}

void ThemeManagerTest::testIdBasedApi()
{
    ThemeManager* const tm = ThemeManager::instance();

    // An unknown id falls back on the system color scheme.

    tm->setCurrentThemeId(QLatin1String("does-not-exist"));
    QCOMPARE(tm->currentThemeId(), QString());
    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());

    // Activate the first scheme listed by KColorSchemeModel, if any.

    KColorSchemeManager* const mgr  = KColorSchemeManager::instance();
    QAbstractItemModel* const model = mgr->model();
    QString schemeId;

    for (int row = 0 ; row < model->rowCount() ; ++row)
    {
        const QString id = model->index(row, 0).data(KColorSchemeModel::IdRole).toString();

        if (!id.isEmpty())
        {
            schemeId = id;
            break;
        }
    }

    if (schemeId.isEmpty())
    {
        QSKIP("No color scheme installed on this machine");
    }

    tm->setCurrentThemeId(schemeId);
    QCOMPARE(tm->currentThemeId(), schemeId);
    QVERIFY(!tm->currentThemeName().isEmpty());

    // The palette darkness is consistent with the active palette.

    const QColor c = qApp->palette().color(QPalette::Window);
    const bool dark = ((c.red()   * 0.2126 +
                        c.green() * 0.7152 +
                        c.blue()  * 0.0722)   < 128.0);

    QCOMPARE(tm->currentPaletteIsDark(), dark);

    // An empty id follows the system color scheme again.

    tm->setCurrentThemeId(QString());
    QCOMPARE(tm->currentThemeId(), QString());
    QCOMPARE(tm->currentThemeName(), tm->defaultThemeName());
}
