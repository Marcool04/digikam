/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-02
 * Description : An unit-test to read Exif sub-second time tags.
 *
 * SPDX-FileCopyrightText: 2026 by Advaith SK
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "subsectime_utest.h"

// Qt includes

#include <QTest>

// Local includes

#include "dmetadata.h"
#include "metaengine.h"

QTEST_GUILESS_MAIN(SubSecTimeTest)

using namespace Digikam;

void SubSecTimeTest::initTestCase()
{
    MetaEngine::initializeExiv2();
}

void SubSecTimeTest::testGetMSecsInfo_data()
{
    QTest::addColumn<QString>("subSec");
    QTest::addColumn<int>("msecs");

    // The tag holds the digits written after the decimal point.

    QTest::newRow("tenths")             << QString::fromLatin1("1")      << 100;
    QTest::newRow("hundredths")         << QString::fromLatin1("12")     << 120;
    QTest::newRow("milliseconds")       << QString::fromLatin1("123")    << 123;
    QTest::newRow("microseconds")       << QString::fromLatin1("123456") << 123;
    QTest::newRow("one leading zero")   << QString::fromLatin1("05")     << 50;
    QTest::newRow("two leading zeros")  << QString::fromLatin1("001")    << 1;
    QTest::newRow("all zeros")          << QString::fromLatin1("000")    << 0;
    QTest::newRow("space padded")       << QString::fromLatin1("05 ")    << 50;
    QTest::newRow("not a number")       << QString::fromLatin1("abc")    << 0;
    QTest::newRow("empty")              << QString::fromLatin1("")       << 0;
    QTest::newRow("negative")           << QString::fromLatin1("-5")     << 0;
    QTest::newRow("plus sign")          << QString::fromLatin1("+5")     << 0;
    QTest::newRow("very long")          << QString::fromLatin1("123456789012") << 123;
    QTest::newRow("blank padded")       << QString::fromLatin1("130     ")     << 130;
    QTest::newRow("unknown, blanks")    << QString::fromLatin1("        ")     << 0;
}

void SubSecTimeTest::testGetMSecsInfo()
{
    QFETCH(QString, subSec);
    QFETCH(int, msecs);

    DMetadata meta;
    QVERIFY(meta.setExifTagString("Exif.Photo.SubSecTimeOriginal", subSec));

    QCOMPARE(meta.getMSecsInfo(), msecs);
}
