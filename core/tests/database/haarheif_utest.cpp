/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Description : Regression test for loading high-bit-depth HEIC images for Haar search
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

// Qt includes

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QTest>

// Local includes

#include "dimg.h"
#include "dpluginloader.h"
#include "dtestdatadir.h"
#include "haariface.h"
#include "metaengine.h"

using namespace Digikam;

class HaarHeifTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    void loadHighBitDepthHeic();
};

void HaarHeifTest::loadHighBitDepthHeic()
{
    // Exercise the DImg fallback even when a Qt HEIF reader is installed.
    QCoreApplication::setLibraryPaths({});

    const auto testData = DTestDataDir::TestData(QStringLiteral("core/tests/database"));

    if (!testData.isValid())
    {
        QSKIP("digiKam test data checkout is unavailable.");
    }

    QFile fixture = testData.file(QStringLiteral("data/haar-10bit.heic"));
    QVERIFY2(fixture.open(QIODevice::ReadOnly), qPrintable(fixture.errorString()));
    QVERIFY2(!fixture.peek(64).startsWith("version https://git-lfs.github.com/spec/v1"),
             "Run git lfs pull in the test-data checkout to download the HEIC fixture.");
    fixture.close();

    const QString path = fixture.fileName();
    QVERIFY(!QImageReader(path).canRead());

    const QFileInfo plugin(qEnvironmentVariable("DIGIKAM_TEST_HEIF_PLUGIN"));
    QVERIFY(plugin.isFile());
    qputenv("DK_PLUGIN_PATH", plugin.absolutePath().toUtf8());
    MetaEngine::initializeExiv2();

    DPluginLoader* const loader = DPluginLoader::instance();
    loader->appendPluginToWhiteList(plugin.baseName());
    loader->init();
    QVERIFY(!loader->allPlugins().isEmpty());

    const DImg original(path);

    if (original.isNull())
    {
        QSKIP("The installed HEIF backend cannot decode the 10-bit HEVC fixture.");
    }

    QVERIFY(original.sixteenBit());
    HaarIface haar;
    QCOMPARE(haar.loadQImage(path).format(), QImage::Format_ARGB32);
}

QTEST_GUILESS_MAIN(HaarHeifTest)

#include "haarheif_utest.moc"
