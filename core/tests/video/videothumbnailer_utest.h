/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-08
 * Description : unit test of the video thumbnail extraction
 *
 * SPDX-FileCopyrightText: 2026 by Mark Cockram
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QTest>

class VideoThumbnailerTest : public QObject
{
    Q_OBJECT

public:

    explicit VideoThumbnailerTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void testOrdinaryClip();
    void testSingleFrameNeedsDecoderDrain();
    void testSingleFrameAudioFirst();
    void testLongNonVideoLeadIn();
    void testUndecodableFile();
    void testNoVideoStream();
    void testMultiFrameDrainClip();
};
