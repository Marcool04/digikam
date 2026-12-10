/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-29
 * Description : an unit-test to check PNG embedded text chunk parsing
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dimgpngtext_utest.h"

// Qt includes

#include <QApplication>
#include <QTest>
#include <QDir>
#include <QTemporaryFile>

// Local includes

#include "digikam_debug.h"
#include "metaengine.h"
#include "dpluginloader.h"

// A 1x1 RGB PNG with two tEXt chunks: a short "Comment" keyword, and a
// 21 characters "Raw profile type exif" keyword as used by ImageMagick.

static const uchar s_pngWithText[] =
{
0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52,
0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x08, 0x02, 0x00, 0x00, 0x00, 0x90, 0x77, 0x53,
0xDE, 0x00, 0x00, 0x00, 0x0D, 0x74, 0x45, 0x58, 0x74, 0x43, 0x6F, 0x6D, 0x6D, 0x65, 0x6E, 0x74,
0x00, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x27, 0x3E, 0x81, 0x20, 0x00, 0x00, 0x00, 0x30, 0x74, 0x45,
0x58, 0x74, 0x52, 0x61, 0x77, 0x20, 0x70, 0x72, 0x6F, 0x66, 0x69, 0x6C, 0x65, 0x20, 0x74, 0x79,
0x70, 0x65, 0x20, 0x65, 0x78, 0x69, 0x66, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
0x20, 0x20, 0x20, 0x0A, 0x62, 0x61, 0x73, 0x65, 0x36, 0x34, 0x70, 0x61, 0x79, 0x6C, 0x6F, 0x61,
0x64, 0x0A, 0x4E, 0xE9, 0x12, 0x64, 0x00, 0x00, 0x00, 0x0C, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9C,
0x63, 0xF8, 0xCF, 0xC0, 0x00, 0x00, 0x03, 0x01, 0x01, 0x00, 0xC9, 0xFE, 0x92, 0xEF, 0x00, 0x00,
0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82
};

QTEST_GUILESS_MAIN(DImgPNGTextTest)

DImgPNGTextTest::DImgPNGTextTest(QObject* const parent)
    : QObject(parent)
{
}

void DImgPNGTextTest::testPNGEmbeddedText()
{
    MetaEngine::initializeExiv2();

    QDir dir(qApp->applicationDirPath());
    qputenv("DK_PLUGIN_PATH", dir.canonicalPath().toUtf8());
    DPluginLoader::instance()->init();

    QVERIFY2(!DPluginLoader::instance()->allPlugins().isEmpty(),
             "Not able to found digiKam plugin in standard paths. Test is aborted...");

    QTemporaryFile file(QDir::temp().absoluteFilePath(QLatin1String("XXXXXX.png")));

    QVERIFY2(file.open(), "Cannot create temporary file for test image");
    QVERIFY2(file.write(reinterpret_cast<const char*>(s_pngWithText), sizeof(s_pngWithText)) == (qint64)sizeof(s_pngWithText),
             "Cannot write test image");
    file.close();

    DImg img(file.fileName());

    QVERIFY2(!img.isNull(), "Cannot load PNG image with DImg plugin");
    QVERIFY2(img.size() == QSize(1, 1), "Incorrect PNG image size...");

    QCOMPARE(img.embeddedText(QLatin1String("Comment")), QString(QLatin1String("Hello")));
    QVERIFY2(img.embeddedText(QLatin1String("Raw profile type exif")).isEmpty(),
             "Raw profile text must not be stored as generic embedded text");

    DPluginLoader::instance()->cleanUp();
}

#include "moc_dimgpngtext_utest.cpp"
