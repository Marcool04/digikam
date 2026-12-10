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

#pragma once

// Qt includes

#include <QString>
#include <QObject>

class TestMarbleDirs : public QObject
{
    Q_OBJECT

public:

    explicit TestMarbleDirs(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void cleanup();

    void testEnvPluginEntryList();
    void testEnvPluginPath();
    void testEnvMultiplePaths();
    void testNoEnvLookup();
};
