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

#pragma once

// Qt includes

#include <QTest>

class DKCameraPortTest : public QObject
{
    Q_OBJECT

public:

    explicit DKCameraPortTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testNormalizedPortPath_data();
    void testNormalizedPortPath();
};
