/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2013-02-18
 * Description : Sync QItemSelectionModel of ItemFilterModel and TableViewModel
 *
 * SPDX-FileCopyrightText: 2017-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2013      by Michael G. Hansen <mike at mghansen dot de>
 * SPDX-FileCopyrightText: 2026      by Anamay Narkar <anamay dot narkar dot 102 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QItemSelectionModel>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSet>

#include <functional>

namespace Digikam
{

class TableViewShared;

class TableViewSelectionModelSyncer : public QObject
{
    Q_OBJECT

public:

    explicit TableViewSelectionModelSyncer(TableViewShared* const sharedObject,
                                           QObject* const parent = nullptr);
    ~TableViewSelectionModelSyncer()                                                   override;

    QModelIndex toSource(const QModelIndex& targetIndex)                         const;
    QModelIndex toTarget(const QModelIndex& sourceIndex)                         const;
    QItemSelection itemSelectionToSource(const QItemSelection& selection)        const;
    QItemSelection itemSelectionToTarget(const QItemSelection& selection)        const;
    int targetModelColumnCount()                                                 const;
    QItemSelection targetIndexToRowItemSelection(const QModelIndex& targetIndex) const;

    void selectRowAndSetCurrentIndex(const QModelIndex& targetIndex,
                                     QItemSelectionModel::SelectionFlags command);

private Q_SLOTS:

    void slotSourceModelReset();
    void slotSourceCurrentChanged(const QModelIndex& current,
                                  const QModelIndex& previous);
    void slotSourceSelectionChanged(const QItemSelection& selected,
                                    const QItemSelection& deselected);

    void slotTargetCurrentChanged(const QModelIndex& current,
                                  const QModelIndex& previous);
    void slotTargetSelectionChanged(const QItemSelection& selected,
                                    const QItemSelection& deselected);
    void slotTargetColumnsInserted(const QModelIndex& parent,
                                   int start, int end);
    void slotTargetModelRowsInserted(const QModelIndex& parent,
                                     int start, int end);
    void slotTargetModelAboutToBeReset();
    void slotTargetModelReset();

    void slotRestoreFromSavedIds();
    void slotSyncPendingInsertedRows();
    void slotDoInitialSync();

public Q_SLOTS:

    void slotSetActive(const bool isActive);

private:

    class Private;
    const QScopedPointer<Private> d;

    TableViewShared* const        s = nullptr;
};

/**
 * @brief Row handle: the column-0 index of a row (all columns share one item).
 */
QModelIndex rowHandleIndex(const QAbstractItemModel* const model,
                           const int row,
                           const QModelIndex& parent);

/**
 * @brief Build a selection covering the given rows, using as few ranges as possible.
 *
 * @p rowsByParent maps a parent index to the rows below it which should be selected.
 * Consecutive rows sharing the same parent are merged into a single
 * QItemSelectionRange spanning all columns of that parent.
 */
QItemSelection rowsToItemSelection(const QAbstractItemModel* const model,
                                   const QMap<QModelIndex, QList<int> >& rowsByParent);

/**
 * @brief Collect the rows of @p model whose image id is in @p imageIds.
 *
 * One model walk: a per-id TableViewModel::indexFromImageId lookup scans
 * the item tree linearly and is quadratic over the id list.
 * @p imageIdOf reads the image id of a row handle.
 */
QMap<QModelIndex, QList<int> > rowsMatchingImageIds(const QAbstractItemModel* const model,
                                                    const QSet<qlonglong>& imageIds,
                                                    const std::function<qlonglong(const QModelIndex&)>& imageIdOf);

bool rangeCoversColumnZero(const QItemSelectionRange& range);

/**
 * selection() returns disjoint ranges (QItemSelection::merge guarantees no
 * overlaps), so summing the heights of the ranges covering column 0 never
 * double-counts a row.
 */
int selectionRowCount(const QItemSelectionModel* const selectionModel);

} // namespace Digikam
