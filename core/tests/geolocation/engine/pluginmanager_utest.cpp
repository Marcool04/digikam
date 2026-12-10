/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-30
 * Description : unit-test to check Marble plugin loading from the build tree,
 *               adapted from Marble's PluginManagerTest.
 *
 * SPDX-FileCopyrightText: 2008 by Patrick Spendrin <ps_ml at gmx dot de>
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * ============================================================ */

#include "pluginmanager_utest.h"

// Qt includes

#include <QApplication>
#include <QDir>
#include <QTest>

// Local includes

#include "MarbleDirs.h"
#include "PluginManager.h"

using namespace Marble;

void TestPluginManager::testPluginLoading()
{
    QDir dir(qApp->applicationDirPath());
    qputenv("DK_PLUGIN_PATH", dir.canonicalPath().toUtf8());

    const int pluginNumber          = MarbleDirs::pluginEntryList(QString(), QDir::Files).size();

    QVERIFY(pluginNumber > 0);

    PluginManager pm;

    const int renderPlugins         = pm.renderPlugins().size();
    const int searchRunnerPlugins   = pm.searchRunnerPlugins().size();
    const int reverseGeocoding      = pm.reverseGeocodingRunnerPlugins().size();
    const int parsingRunnerPlugins  = pm.parsingRunnerPlugins().size();

    QVERIFY(renderPlugins > 0);
    QVERIFY(reverseGeocoding > 0);
    QVERIFY(parsingRunnerPlugins > 0);

    QCOMPARE(renderPlugins + searchRunnerPlugins + reverseGeocoding + parsingRunnerPlugins,
             pluginNumber);
}

QTEST_MAIN(TestPluginManager)

#include "moc_pluginmanager_utest.cpp"
