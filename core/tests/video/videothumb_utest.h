/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-05
 * Description : an unit-test to check video thumbnail extraction
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class VideoThumbTest : public QObject
{
    Q_OBJECT

public:

    explicit VideoThumbTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testUnknownDurationIsZeroSeconds();
    void testThumbnailFromUnknownDurationFile();
    void testThumbnailFromVideo();
    void testPacketSearchBudgetExhausted();
    void testDrainKeepsLastFrame();
    void testSeekAfterDrainStillDecodes();
    void testSeekWalkDrainsAtStreamEnd();
    void testSeekWalkRecoversFrameOnDrainClip();
};
