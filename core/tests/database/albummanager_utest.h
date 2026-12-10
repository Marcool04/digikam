/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-10-30
 * Description : an unit-test to check current-albums cleanup on album deletion
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QDateTime>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QObject>

namespace Digikam
{
class Album;
class TAlbum;
class PAlbum;
}

class TestAlbumManager : public QObject
{
    Q_OBJECT

public:

    explicit TestAlbumManager(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    void testRemoveFromCurrentAlbums();
    void testSetCurrentAlbumsEmptyList();
    void testRestoreLateTag();
    void testRestoreLateTagNotifies();
    void testRemoveLateTag();
    void testRemoveLateTagCleansPendingState();
    void testRestoreLatePartialTag();
    void testRestoreLatePartialTagNotifies();
    void testRecursiveTagCheckReachesGrandchild();
    void testNonRecursiveTagCheckLeavesGrandchildUnchecked();
    void testImageQualityRestoresSelectedTag();
    void testImageQualityRestoresExactTagSelection();
    void testImageQualityRestoresTagSummary();
    void testImageQualityRestoresDescendantOfSelectedTag();
    void testImageQualityRestoresPartiallyCheckedDescendant();
    void testImageQualityRestoresSelectedAlbum();
    void testImageQualityRestoresAlbumSummary();
    void testImageQualityRestoresAllAlbumsMode();
    void testImageQualityRestoresPartiallyCheckedAlbum();
    void testImageQualityRestoresAllTagsMode();
    void testImageQualityRestoreNotifiesCheckedTag();
    void testImageQualityRestoreNotificationCount();
    void testImageQualityRestoreShowsTagClearButton();
    void testImageQualityRestoreUpdatesTagsTabText();
    void testImageQualityRestoreEmitsSelectionChanged();
    void testImageQualityRestoresPartialSummary();
    void testDeleteCurrentTAlbum();
    void testDeleteCurrentSAlbum();
    void testScanRebuildClearsCurrentSAlbum();
    void testScanRemovesDeletedTAlbum();
    void testScanRemovesDeletedTAlbumTree();
    void testScanRemovesNestedStaleTAlbums();
    void testScanRecreatesMovedTAlbum();
    void testScanKeepsInternalTAlbum();
    void testScanKeepsTAlbumsOnFailedScanQuery();
    void testScanKeepsSAlbumsOnFailedScanQuery();
    void testScanKeepsPAlbumsOnFailedScanQuery();
    void testDeleteCurrentPAlbum();
    void testDeleteCurrentDAlbum();
    void testAlbumHistoryPurgeFromBackward();
    void testAlbumHistoryPurgeFromForward();
    void testAlbumHistoryPurgeOnRealDeletion();
    void testAlbumHistoryPurgeOnScanRemoval();
    void testAlbumHistoryPurgeCurrentEntry();
    void testAlbumHistoryPurgeRefillsForward();
    void testAlbumHistoryDeletionBracketGuard();
    void testAlbumHistoryIgnoresDeletionDrivenChanges();
    void testAlbumHistoryKeepsEntriesOnTAlbumMove();
    void testAlbumHistoryIgnoresMoveWindowChanges();
    void testAlbumHistoryPurgesTAlbumAfterMove();
    void testAlbumHistoryPurgesOnMergedTAlbum();
    void testAlbumHistoryPurgesStoredPositions();

private:

    void verifyRestoreLateTag(Qt::CheckState expectedState, bool checkNotification);
    void verifyRemoveLateTag(bool checkReuse);
    void prepareImageQualitySelection(Digikam::Album* album);
    void setupSelectedPhysicalAlbum();

    QString m_dbPath;
    QString m_palbumFolderPath;
    Digikam::TAlbum* m_checkStateParent     = nullptr;
    Digikam::TAlbum* m_checkStateGrandchild = nullptr;
    Digikam::PAlbum* m_selectedPhysicalAlbum = nullptr;
    Digikam::PAlbum* m_albumChild            = nullptr;
    QMap<QString, bool>        m_savedQualityBooleans;
    QMap<QString, QStringList> m_savedQualityLists;
    bool                       m_qualitySelectionPrepared = false;

Q_SIGNALS:

    void datesJobData(const QMap<QDateTime, int>& map);
};
