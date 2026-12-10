/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-30
 * Description : an unit-test to check MarbleDirs plugin path lookups
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "marbledirs_utest.h"

// Qt includes

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

// Local includes

#include "MarbleDirs.h"

using namespace Marble;

namespace
{

QString createFile(const QString& path)
{
    QFile file(path);

    if (!file.open(QIODevice::WriteOnly))
    {
        return QString();
    }

    file.close();

    return QFileInfo(path).canonicalFilePath();
}

} // namespace

void TestMarbleDirs::cleanup()
{
    qunsetenv("DK_PLUGIN_PATH");
}

void TestMarbleDirs::testEnvPluginEntryList()
{
    QTemporaryDir base;
    const QString pluginRoot   = base.filePath(QLatin1String("plugins/digikam"));

    QDir(pluginRoot).mkpath(QLatin1String("marble"));

    const QString marblePlugin = createFile(pluginRoot + QLatin1String("/marble/AtmospherePlugin.so"));

    QVERIFY(!marblePlugin.isEmpty());
    QVERIFY(!createFile(pluginRoot + QLatin1String("/Generic_Dummy_Plugin.so")).isEmpty());
    qputenv("DK_PLUGIN_PATH", QFile::encodeName(pluginRoot));

    QCOMPARE(MarbleDirs::pluginEntryList(QString(), QDir::Files),
             QStringList() << QLatin1String("AtmospherePlugin.so"));
}

void TestMarbleDirs::testEnvPluginPath()
{
    QTemporaryDir base;
    const QString pluginRoot   = base.filePath(QLatin1String("plugins/digikam"));

    QDir(pluginRoot).mkpath(QLatin1String("marble"));

    const QString marblePlugin = createFile(pluginRoot + QLatin1String("/marble/AtmospherePlugin.so"));

    QVERIFY(!marblePlugin.isEmpty());
    QVERIFY(!createFile(pluginRoot + QLatin1String("/Generic_Dummy_Plugin.so")).isEmpty());
    qputenv("DK_PLUGIN_PATH", QFile::encodeName(pluginRoot));

    QCOMPARE(MarbleDirs::pluginPath(QLatin1String("AtmospherePlugin.so")), marblePlugin);
    QVERIFY(MarbleDirs::pluginPath(QLatin1String("Generic_Dummy_Plugin.so")).isEmpty());
    QVERIFY(MarbleDirs::pluginPath(QLatin1String("MissingPlugin.so")).isEmpty());
}

void TestMarbleDirs::testEnvMultiplePaths()
{
    QTemporaryDir base;
    const QString firstRoot    = base.filePath(QLatin1String("plugins/digikam"));
    const QString secondRoot   = base.filePath(QLatin1String("other/digikam"));

    QDir(firstRoot).mkpath(QLatin1String("marble"));
    QDir(secondRoot).mkpath(QLatin1String("marble"));

    const QString firstPlugin  = createFile(firstRoot + QLatin1String("/marble/AtmospherePlugin.so"));
    const QString secondPlugin = createFile(secondRoot + QLatin1String("/marble/OsmPlugin.so"));

    QVERIFY(!firstPlugin.isEmpty());
    QVERIFY(!secondPlugin.isEmpty());
    QVERIFY(!createFile(secondRoot + QLatin1String("/marble/AtmospherePlugin.so")).isEmpty());

    const QByteArray dkenv     = QFile::encodeName(firstRoot) + ';' +
                                 QFile::encodeName(secondRoot) + QByteArray(";;");

    qputenv("DK_PLUGIN_PATH", dkenv);

    QCOMPARE(MarbleDirs::pluginEntryList(QString(), QDir::Files),
             QStringList() << QLatin1String("AtmospherePlugin.so")
                           << QLatin1String("OsmPlugin.so"));

    QCOMPARE(MarbleDirs::pluginPath(QLatin1String("AtmospherePlugin.so")), firstPlugin);
    QCOMPARE(MarbleDirs::pluginPath(QLatin1String("OsmPlugin.so")), secondPlugin);
}

void TestMarbleDirs::testNoEnvLookup()
{
    QTemporaryDir base;
    const QString pluginRoot = base.filePath(QLatin1String("plugins/digikam"));

    QDir(pluginRoot).mkpath(QLatin1String("marble"));

    QVERIFY(!createFile(pluginRoot + QLatin1String("/marble/TestMarbleDirsUniquePlugin.so")).isEmpty());

    qunsetenv("DK_PLUGIN_PATH");

    QVERIFY(!MarbleDirs::pluginEntryList(QString(), QDir::Files)
             .contains(QLatin1String("TestMarbleDirsUniquePlugin.so")));

    QVERIFY(MarbleDirs::pluginPath(QLatin1String("TestMarbleDirsUniquePlugin.so")).isEmpty());
}

QTEST_GUILESS_MAIN(TestMarbleDirs)

#include "moc_marbledirs_utest.cpp"
