/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-08-25
 * Description : unit test for LoadingCache failed-thumbnail marker lifecycle
 *
 * SPDX-FileCopyrightText: 2026 by Mark Cockram <kde at cockram dot me>
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QObject>

class LoadingCacheTest : public QObject
{
    Q_OBJECT

public:

    explicit LoadingCacheTest(QObject* const parent = nullptr);

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    void testPutAndQuery();
    void testRemoveSingleKey();
    void testRemoveAll();
    void testNotifyFileChanged();
    void testMultipleKeysPerFilePath();
    void testEmptyFilePath();
    void testFailedThumbnailIsMarkedAfterOnePipelineRun();
    void testRepeatedFailedRequestsSkipThePipeline();
    void testValidThumbnailIsCreatedAndCached();
    void testCachedThumbnailSurvivesSourceRemoval();
    void testStorageOnlyLookupReturnsNullWithoutMarking();
    void testFullRequestAfterStorageOnlyMarksTheFailure();
};
