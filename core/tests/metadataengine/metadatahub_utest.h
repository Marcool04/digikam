/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-30
 * Description : unit-test to check MetadataHub rating write behavior
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class MetadataHubTest : public QObject
{
    Q_OBJECT

public:

    explicit MetadataHubTest(QObject* const parent = nullptr);

private Q_SLOTS:

    void initTestCase();

    void testNoRatingIsNotWritten();
    void testRatingIsWritten();
};
