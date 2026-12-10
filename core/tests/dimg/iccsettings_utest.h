/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-01
 * Description : unit tests for IccSettings monitor profile resolution.
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QTest>
#include <QObject>

class IccSettingsTest : public QObject
{
    Q_OBJECT

public:

    explicit IccSettingsTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testMonitorProfileFallbackAndCaching();
    void testMonitorProfileFromSystemSafeWithNullWidget();
    void testCompositorColorManagedDefaultAndSafe();
    void testDisplayTransformSRGBContract();
    void testCompositorGamma22TargetContract();
};
