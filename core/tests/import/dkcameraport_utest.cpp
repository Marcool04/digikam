/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-16
 * Description : a test for the camera network port path normalization
 *
 * SPDX-FileCopyrightText: 2026 by Andrei Buneyeu <yankeppey at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "dkcameraport_utest.h"

// Local includes

#include "dkcamera.h"

QTEST_GUILESS_MAIN(DKCameraPortTest)

using namespace Digikam;

void DKCameraPortTest::testNormalizedPortPath_data()
{
    QTest::addColumn<QString>("stored");
    QTest::addColumn<QString>("expected");

    // The camera dialog stores the address zero-padded for display, and
    // GPhoto2 reads a padded octet as octal.

    QTest::newRow("padded ptpip")       << QString::fromLatin1("ptpip:192.168.000.010")
                                        << QString::fromLatin1("ptpip:192.168.0.10");
    QTest::newRow("padded ip")          << QString::fromLatin1("ip:192.168.000.010")
                                        << QString::fromLatin1("ip:192.168.0.10");
    QTest::newRow("padded throughout")  << QString::fromLatin1("ip:010.000.000.001")
                                        << QString::fromLatin1("ip:10.0.0.1");
    QTest::newRow("partly padded")      << QString::fromLatin1("ip:010.1.1.1")
                                        << QString::fromLatin1("ip:10.1.1.1");

    QTest::newRow("clean ptpip")        << QString::fromLatin1("ptpip:192.168.0.10")
                                        << QString::fromLatin1("ptpip:192.168.0.10");
    QTest::newRow("clean ip")           << QString::fromLatin1("ip:192.168.0.10")
                                        << QString::fromLatin1("ip:192.168.0.10");

    // libgphoto2 writes an address and a port when it finds a camera over
    // mDNS, and its ptpip driver takes a third field for the event port.

    QTest::newRow("mDNS default port")  << QString::fromLatin1("ptpip:10.0.0.11:15740")
                                        << QString::fromLatin1("ptpip:10.0.0.11:15740");
    QTest::newRow("ptpip with port")    << QString::fromLatin1("ptpip:192.168.0.10:80")
                                        << QString::fromLatin1("ptpip:192.168.0.10:80");
    QTest::newRow("ip with port")       << QString::fromLatin1("ip:192.168.0.10:80")
                                        << QString::fromLatin1("ip:192.168.0.10:80");
    QTest::newRow("ptpip event port")   << QString::fromLatin1("ptpip:10.0.0.11:15740:15741")
                                        << QString::fromLatin1("ptpip:10.0.0.11:15740:15741");

    QTest::newRow("hostname")           << QString::fromLatin1("ip:camera.local")
                                        << QString::fromLatin1("ip:camera.local");
    QTest::newRow("octet out of range") << QString::fromLatin1("ptpip:192.168.0.300")
                                        << QString::fromLatin1("ptpip:192.168.0.300");
    QTest::newRow("empty octet")        << QString::fromLatin1("ptpip:192.168..10")
                                        << QString::fromLatin1("ptpip:192.168..10");
    QTest::newRow("too few octets")     << QString::fromLatin1("ip:192.168.1")
                                        << QString::fromLatin1("ip:192.168.1");

    QTest::newRow("usb")                << QString::fromLatin1("usb:001,017")
                                        << QString::fromLatin1("usb:001,017");
    QTest::newRow("serial")             << QString::fromLatin1("serial:/dev/ttyS0")
                                        << QString::fromLatin1("serial:/dev/ttyS0");
    QTest::newRow("empty")              << QString()
                                        << QString();
}

void DKCameraPortTest::testNormalizedPortPath()
{
    QFETCH(QString, stored);
    QFETCH(QString, expected);

    QCOMPARE(DKCamera::normalizedPortPath(stored), expected);

    // Normalizing an already normalized path must not change it again.

    QCOMPARE(DKCamera::normalizedPortPath(expected), expected);
}
