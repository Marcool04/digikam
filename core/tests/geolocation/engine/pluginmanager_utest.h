/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-30
 * Description : unit-test to check Marble plugin loading from the build tree,
 *               adapted from Marble's PluginManagerTest.
 *
 * SPDX-FileCopyrightText: 2008 by Patrick Spendrin <ps_ml at gmx dot de>
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QString>
#include <QObject>

class TestPluginManager : public QObject
{
    Q_OBJECT

public:

    explicit TestPluginManager(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testPluginLoading();
};
