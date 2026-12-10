/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-22
 * Description : an unit-test for IccManager::getTransform profile assignment
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QTest>

// Local includes

#include "dimg.h"
#include "iccmanager.h"
#include "iccsettingscontainer.h"

using namespace Digikam;

class TestIccManager : public IccManager
{
public:

    explicit TestIccManager(const DImg& image, const ICCSettingsContainer& settings)
        : IccManager(image, settings)
    {
    }

    using IccManager::getTransform;
};

// ---

class IccManagerTest : public QObject
{
    Q_OBJECT

public:

    explicit IccManagerTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testRetagCarriesAssignedProfile();
    void testLeaveFileUntaggedSkipsAssignment();
    void testSameInputProfileSkipsAssignment();
    void testConvertToWorkspaceSetsOutputProfile();
};
