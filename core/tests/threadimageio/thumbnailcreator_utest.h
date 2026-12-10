/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-05
 * Description : an unit-test to check thumbnail creation fallback chain
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class ThumbnailCreatorTest : public QObject
{
    Q_OBJECT

public:

    explicit ThumbnailCreatorTest(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void testNonRawFileSkipsRawPreviewAttempt();
    void testRawFileStillReachesRawPreview();
    void testThumbnailFromRawFile();
    void testAudioFileAttemptsThumbnail();
    void testAudioCoverThumbnail();
    void testUnrecognizedFileTypeStillAttemptsGeneration();
    void testImageThumbnailStillGenerated();
    void testCorruptImageStillWarns();
    void testVideoFileIsNotSkipped();
    void testVideoThumbnailIsGenerated();
};
