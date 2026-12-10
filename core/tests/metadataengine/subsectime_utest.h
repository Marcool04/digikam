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

#pragma once

// Qt includes

#include <QObject>

class SubSecTimeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    void initTestCase();
    void testGetMSecsInfo_data();
    void testGetMSecsInfo();
};
