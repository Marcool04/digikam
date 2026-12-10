/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-06
 * Description : a unit test to check that ExifTool ends when digiKam dies without shutting it down
 *
 * SPDX-FileCopyrightText: 2026 by Justus Schwartz <justus at gmx dot li>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class ExifToolOrphanTest : public QObject
{
    Q_OBJECT

public:

    explicit ExifToolOrphanTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testExifToolEndsWhenParentIsKilled();
};
