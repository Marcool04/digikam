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

#include "tableview_selection_model_syncer.h"

// C++ includes

#include <algorithm>

// Qt includes

#include <QMap>
#include <QSet>
#include <QTimer>

// Local includes

#include "digikam_debug.h"
#include "itemfiltermodel.h"
#include "tableview_model.h"
#include "tableview_shared.h"

namespace Digikam
{

QModelIndex rowHandleIndex(const QAbstractItemModel* const model, const int row, const QModelIndex& parent)
{
    // all columns of a row share one item, so column 0 addresses the row

    return model->index(row, 0, parent);
}

QItemSelection rowsToItemSelection(const QAbstractItemModel* const model,
                                   const QMap<QModelIndex, QList<int> >& rowsByParent)
{
    QItemSelection selection;

    if (!model)
    {
        return selection;
    }

    for (auto it = rowsByParent.constBegin() ; it != rowsByParent.constEnd() ; ++it)
    {
        const int lastColumn = model->columnCount(it.key()) - 1;

        if (lastColumn < 0)
        {
            continue;
        }

        QList<int> rows = it.value();
        std::sort(rows.begin(), rows.end());
        rows.erase(std::unique(rows.begin(), rows.end()), rows.end());

        for (int first = 0 ; first < rows.count() ; )
        {
            int last = first;

            while (((last + 1) < rows.count()) && (rows.at(last + 1) == (rows.at(last) + 1)))
            {
                ++last;
            }

            selection.append(QItemSelectionRange(rowHandleIndex(model, rows.at(first), it.key()),
                                                 model->index(rows.at(last), lastColumn, it.key())));

            first = last + 1;
        }
    }

    return selection;
}

QMap<QModelIndex, QList<int> > rowsMatchingImageIds(const QAbstractItemModel* const model,
                                                    const QSet<qlonglong>& imageIds,
                                                    const std::function<qlonglong(const QModelIndex&)>& imageIdOf)
{
    QMap<QModelIndex, QList<int> > rowsByParent;

    if (!model || imageIds.isEmpty())
    {
        return rowsByParent;
    }

    QList<QModelIndex> parentsToVisit;
    parentsToVisit << QModelIndex();

    while (!parentsToVisit.isEmpty())
    {
        const QModelIndex parent = parentsToVisit.takeLast();
        const int rowCount       = model->rowCount(parent);

        for (int row = 0 ; row < rowCount ; ++row)
        {
            const QModelIndex index = rowHandleIndex(model, row, parent);

            if (imageIds.contains(imageIdOf(index)))
            {
                rowsByParent[parent] << row;
            }

            if (model->hasChildren(index))
            {
                parentsToVisit << index;
            }
        }
    }

    return rowsByParent;
}

bool rangeCoversColumnZero(const QItemSelectionRange& range)
{
    // left() is never negative, so this asks for the column-0 cell

    return (range.left() <= 0) && (range.right() >= 0);
}

int selectionRowCount(const QItemSelectionModel* const selectionModel)
{
    if (!selectionModel)
    {
        return 0;
    }

    int count = 0;

    const QItemSelection selection = selectionModel->selection();

    for (const QItemSelectionRange& range : selection)
    {
        if (rangeCoversColumnZero(range))
        {
            count += range.height();
        }
    }

    return count;
}

class Q_DECL_HIDDEN TableViewSelectionModelSyncer::Private
{
public:

    Private() = default;

public:

    bool             syncing              = false;

    /**
     * @note Snapshot taken in slotTargetModelAboutToBeReset. storing image IDs
     *       rather than model indexes, which become stale
     *       after a model reset.
     */

    QList<qlonglong> savedImageIds;
    qlonglong        savedCurrentImageId  = -1;
    bool             hasSavedSelection    = false;

    /**
     * @note Source-selected rows seen in slotTargetModelRowsInserted, waiting
     *       to be applied in one batch by slotSyncPendingInsertedRows. Image
     *       IDs rather than rows: the model inserts at sorted positions, so
     *       later insertions shift the rows recorded earlier.
     */

    QList<qlonglong> pendingInsertedIds;
    bool             pendingInsertedSyncScheduled = false;
};

TableViewSelectionModelSyncer::TableViewSelectionModelSyncer(TableViewShared* const sharedObject,
                                                             QObject* const parent)
    : QObject(parent),
      d      (new Private),
      s      (sharedObject)
{
    connect(s->imageFilterSelectionModel, SIGNAL(currentChanged(QModelIndex,QModelIndex)),
            this, SLOT(slotSourceCurrentChanged(QModelIndex,QModelIndex)));

    connect(s->imageFilterSelectionModel, SIGNAL(selectionChanged(QItemSelection,QItemSelection)),
            this, SLOT(slotSourceSelectionChanged(QItemSelection,QItemSelection)));

    connect(s->tableViewSelectionModel, SIGNAL(currentChanged(QModelIndex,QModelIndex)),
            this, SLOT(slotTargetCurrentChanged(QModelIndex,QModelIndex)));

    connect(s->tableViewSelectionModel, SIGNAL(selectionChanged(QItemSelection,QItemSelection)),
            this, SLOT(slotTargetSelectionChanged(QItemSelection,QItemSelection)));

    connect(s->tableViewModel, SIGNAL(columnsInserted(QModelIndex,int,int)),
            this, SLOT(slotTargetColumnsInserted(QModelIndex,int,int)));

    connect(s->tableViewModel, SIGNAL(modelAboutToBeReset()),
            this, SLOT(slotTargetModelAboutToBeReset()));

    connect(s->tableViewModel, SIGNAL(modelReset()),
            this, SLOT(slotTargetModelReset()));

    connect(s->tableViewModel, SIGNAL(rowsInserted(QModelIndex,int,int)),
            this, SLOT(slotTargetModelRowsInserted(QModelIndex,int,int)));

    /**
     * @todo This is necessary to re-sync the selection when tags are added to images.
     *       Check whether both are necessary or whether we need more.
     */

    connect(s->imageFilterModel, SIGNAL(layoutChanged()),
            this, SLOT(slotSourceModelReset()));

    connect(s->imageFilterModel, SIGNAL(modelReset()),
            this, SLOT(slotSourceModelReset()));

    slotDoInitialSync();
}

TableViewSelectionModelSyncer::~TableViewSelectionModelSyncer()
{
}

QModelIndex TableViewSelectionModelSyncer::toSource(const QModelIndex& tableViewIndex) const
{
    return s->tableViewModel->toItemFilterModelIndex(tableViewIndex);
}

QModelIndex TableViewSelectionModelSyncer::toTarget(const QModelIndex& sourceIndex) const
{
    return s->tableViewModel->fromItemFilterModelIndex(sourceIndex);
}

int TableViewSelectionModelSyncer::targetModelColumnCount() const
{
    return s->tableViewModel->columnCount(QModelIndex());
}

QItemSelection TableViewSelectionModelSyncer::targetIndexToRowItemSelection(const QModelIndex& targetIndex) const
{
    const int row                 = targetIndex.row();
    const QModelIndex topLeft     = rowHandleIndex(s->tableViewModel, row, targetIndex.parent());
    const QModelIndex bottomRight = s->tableViewModel->index(row, targetModelColumnCount()-1, targetIndex.parent());
    const QItemSelection mySelection(topLeft, bottomRight);

    return mySelection;
}

void TableViewSelectionModelSyncer::selectRowAndSetCurrentIndex(const QModelIndex& targetIndex,
                                                               const QItemSelectionModel::SelectionFlags command)
{
    // Rows expands the selection to the whole row inside Qt's single select()
    // call; setCurrentIndex alone would select only the passed cell and emit
    // selectionChanged before any row extension could run

    QItemSelectionModel::SelectionFlags flags = command;

    if (command & (QItemSelectionModel::Select | QItemSelectionModel::Deselect | QItemSelectionModel::Toggle))
    {
        flags |= QItemSelectionModel::Rows;
    }

    s->tableViewSelectionModel->setCurrentIndex(targetIndex, flags);
}

void TableViewSelectionModelSyncer::slotDoInitialSync()
{
    if (!s->isActive)
    {
        return;
    }

    d->syncing                           = true;

    // the full sync below covers any rows still waiting for the batched sync

    d->pendingInsertedIds.clear();
    d->pendingInsertedSyncScheduled = false;

    s->tableViewSelectionModel->clearSelection();

    const QItemSelection sourceSelection = s->imageFilterSelectionModel->selection();
    const QItemSelection targetSelection = itemSelectionToTarget(sourceSelection);
    s->tableViewSelectionModel->select(targetSelection, QItemSelectionModel::Select);

    const QModelIndex targetIndexCurrent = toTarget(s->imageFilterSelectionModel->currentIndex());
    s->tableViewSelectionModel->setCurrentIndex(targetIndexCurrent, QItemSelectionModel::NoUpdate);

    d->syncing                           = false;
}

void TableViewSelectionModelSyncer::slotSourceCurrentChanged(const QModelIndex& current,
                                                             const QModelIndex& previous)
{
    if (!s->isActive)
    {
        return;
    }

    Q_UNUSED(previous)

    if (d->syncing)
    {
        return;
    }

    d->syncing                           = true;

    // we have to select the whole row of the target index

    selectRowAndSetCurrentIndex(toTarget(current), QItemSelectionModel::Select);

    d->syncing                           = false;
}

QItemSelection TableViewSelectionModelSyncer::itemSelectionToSource(const QItemSelection& selection) const
{
    /**
     * @note Build merged ranges instead of one range per row: the selection
     *       model and the selectionChanged handlers scan the range list, so a
     *       per-row fragmented selection makes every subsequent operation on
     *       it quadratic in the number of selected rows.
     */

    QMap<QModelIndex, QList<int> > rowsByParent;

    for (const QItemSelectionRange& range : std::as_const(selection))
    {
        const int firstRow = range.top();
        const int lastRow  = range.bottom();

        for (int row = firstRow ; row <= lastRow ; ++row)
        {
            const QModelIndex tableViewIndex = rowHandleIndex(s->tableViewModel, row, range.parent());
            const QModelIndex sourceIndex    = s->tableViewModel->toItemFilterModelIndex(tableViewIndex);

            if (sourceIndex.isValid())
            {
                rowsByParent[sourceIndex.parent()] << sourceIndex.row();
            }
        }
    }

    // the image-filter model is single-column, so its rows span column 0 only

    const QItemSelection sourceSelection = rowsToItemSelection(s->imageFilterModel, rowsByParent);

    return sourceSelection;
}

QItemSelection TableViewSelectionModelSyncer::itemSelectionToTarget(const QItemSelection& selection) const
{
    QSet<qlonglong> imageIds;

    for (const QItemSelectionRange& range : std::as_const(selection))
    {
        const int firstRow = range.top();
        const int lastRow  = range.bottom();

        for (int row = firstRow ; row <= lastRow ; ++row)
        {
            const QModelIndex sourceIndex = rowHandleIndex(s->imageFilterModel, row, range.parent());
            const qlonglong   id          = s->imageFilterModel->imageId(sourceIndex);

            if (id > 0)
            {
                imageIds.insert(id);
            }
        }
    }

    const QMap<QModelIndex, QList<int> > targetRows = rowsMatchingImageIds(s->tableViewModel, imageIds,
                                        [this](const QModelIndex& index) { return s->tableViewModel->imageId(index); });

    return rowsToItemSelection(s->tableViewModel, targetRows);
}

void TableViewSelectionModelSyncer::slotSourceSelectionChanged(const QItemSelection& selected,
                                                               const QItemSelection& deselected)
{
    if (!s->isActive)
    {
        return;
    }

    if (d->syncing)
    {
        return;
    }

    d->syncing                             = true;

    const QItemSelection targetSelection   = itemSelectionToTarget(selected);
    s->tableViewSelectionModel->select(targetSelection, QItemSelectionModel::Select);

    const QItemSelection targetDeselection = itemSelectionToTarget(deselected);
    s->tableViewSelectionModel->select(targetDeselection, QItemSelectionModel::Deselect);

    d->syncing                             = false;
}

void TableViewSelectionModelSyncer::slotTargetCurrentChanged(const QModelIndex& current,
                                                             const QModelIndex& previous)
{
    if (!s->isActive)
    {
        return;
    }

    Q_UNUSED(previous)

    if (d->syncing)
    {
        return;
    }

    d->syncing                           = true;

    const QModelIndex sourceIndexCurrent = toSource(current);
    s->imageFilterSelectionModel->setCurrentIndex(sourceIndexCurrent, QItemSelectionModel::Select);

    d->syncing                           = false;
}

void TableViewSelectionModelSyncer::slotTargetSelectionChanged(const QItemSelection& selected,
                                                               const QItemSelection& deselected)
{
    if (!s->isActive)
    {
        return;
    }

    if (d->syncing)
    {
        return;
    }

    d->syncing                             = true;

    const QItemSelection sourceSelection   = itemSelectionToSource(selected);
    s->imageFilterSelectionModel->select(sourceSelection, QItemSelectionModel::Select);

    const QItemSelection sourceDeselection = itemSelectionToSource(deselected);
    s->imageFilterSelectionModel->select(sourceDeselection, QItemSelectionModel::Deselect);

    d->syncing                             = false;
}

void TableViewSelectionModelSyncer::slotSourceModelReset()
{
    // QAbstractItemModel will also react to the modelReset signal
    // make sure we transfer the update after that.

    QTimer::singleShot(0, this, SLOT(slotDoInitialSync()));
}

void TableViewSelectionModelSyncer::slotTargetColumnsInserted(const QModelIndex& parent,
                                                              int start, int end)
{
    if (!s->isActive)
    {
        return;
    }

    Q_UNUSED(parent)
    Q_UNUSED(start)
    Q_UNUSED(end)

    if (d->syncing)
    {
        return;
    }

    /**
     * @note New columns were inserted. We have to make sure that all selected rows include the new columns.
     * We just re-perform the initial synchronization.
     *
     * @todo There may be more efficient ways.
     */

    slotDoInitialSync();
}

void Digikam::TableViewSelectionModelSyncer::slotSetActive(const bool isActive)
{
    if (isActive)
    {
        slotSourceModelReset();
    }
}

void Digikam::TableViewSelectionModelSyncer::slotTargetModelAboutToBeReset()
{
    d->savedImageIds.clear();
    d->savedCurrentImageId = -1;

    const QItemSelection selected = s->tableViewSelectionModel->selection();

    for (const QItemSelectionRange& range : std::as_const(selected))
    {
        if (!rangeCoversColumnZero(range))
        {
            continue;
        }

        for (int row = range.top() ; row <= range.bottom() ; ++row)
        {
            const qlonglong id = s->tableViewModel->imageId(rowHandleIndex(s->tableViewModel, row, range.parent()));

            if (id > 0)
            {
                d->savedImageIds.append(id);
            }
        }
    }

    // rows recorded for the batched sync but not applied yet belong
    // to the snapshot as well

    d->savedImageIds << d->pendingInsertedIds;
    d->pendingInsertedIds.clear();

    // a sync queued before the reset must not run against the rebuilt model

    d->pendingInsertedSyncScheduled = false;

    const QModelIndex currentTarget = s->tableViewSelectionModel->currentIndex();

    if (currentTarget.isValid())
    {
        d->savedCurrentImageId = s->tableViewModel->imageId(currentTarget);
    }

    d->hasSavedSelection = true;
    d->syncing           = true;
}

void Digikam::TableViewSelectionModelSyncer::slotTargetModelReset()
{
    d->syncing = false;

    if (!d->hasSavedSelection)
    {
        slotDoInitialSync();
        return;
    }

    // imageFilterModel may itself be mid-reset when tableViewModel fires modelReset,
    // Deferring the restore after a tick to let all pending updates complete/get queued for completion.

    QTimer::singleShot(0, this, SLOT(slotRestoreFromSavedIds()));
}

void Digikam::TableViewSelectionModelSyncer::slotRestoreFromSavedIds()
{
    if (!d->hasSavedSelection)
    {
        return;
    }

    d->hasSavedSelection = false;

    if (!s->isActive || d->savedImageIds.isEmpty())
    {
        return;
    }

    d->syncing = true;

    s->tableViewSelectionModel->clearSelection();
    s->imageFilterSelectionModel->clearSelection();

    const QSet<qlonglong> savedIdSet(d->savedImageIds.constBegin(),
                                     d->savedImageIds.constEnd());
    const QMap<QModelIndex, QList<int> > targetRows = rowsMatchingImageIds(s->tableViewModel, savedIdSet,
                                        [this](const QModelIndex& index) { return s->tableViewModel->imageId(index); });
    QMap<QModelIndex, QList<int> > sourceRows;

    for (auto it = targetRows.constBegin() ; it != targetRows.constEnd() ; ++it)
    {
        for (const int row : it.value())
        {
            const QModelIndex sourceIndex = toSource(rowHandleIndex(s->tableViewModel, row, it.key()));

            if (sourceIndex.isValid())
            {
                sourceRows[sourceIndex.parent()] << sourceIndex.row();
            }
        }
    }

    /**
     * @note Restore the whole selection with one select() call per selection model.
     *       Every call emits selectionChanged, and the connected handlers walk the
     *       complete selection, so selecting the saved items one by one is quadratic
     *       in the number of restored items and freezes the UI on large selections.
     */

    const QItemSelection targetSelection = rowsToItemSelection(s->tableViewModel, targetRows);
    s->tableViewSelectionModel->select(targetSelection, QItemSelectionModel::Select);

    // the image-filter model is single-column, so its restored rows span column 0 only

    const QItemSelection sourceSelection = rowsToItemSelection(s->imageFilterModel, sourceRows);
    s->imageFilterSelectionModel->select(sourceSelection, QItemSelectionModel::Select);

    if (d->savedCurrentImageId > 0)
    {
        const QModelIndex targetCurrent = s->tableViewModel->indexFromImageId(d->savedCurrentImageId);

        if (targetCurrent.isValid())
        {
            s->tableViewSelectionModel->setCurrentIndex(targetCurrent, QItemSelectionModel::NoUpdate);

            const QModelIndex sourceCurrent = toSource(targetCurrent);
            s->imageFilterSelectionModel->setCurrentIndex(sourceCurrent, QItemSelectionModel::NoUpdate);
        }
    }

    d->syncing = false;
}

void Digikam::TableViewSelectionModelSyncer::slotTargetModelRowsInserted(const QModelIndex& parent,
                                                                         int start, int end)
{
    if (!s->isActive)
    {
        return;
    }

    /**
     * @note Look up the state of the source indexes and record the selected
     *       ones. The model fills incrementally, one rowsInserted signal per
     *       row, and selecting here row by row emits one selectionChanged per
     *       row whose handlers walk the complete selection - quadratic work
     *       which freezes the UI while a large model refills under an active
     *       selection. Only record the rows here; slotSyncPendingInsertedRows
     *       applies them in one select() call once the fill burst is over.
     */

    for (int i = start ; i <= end ; ++i)
    {
        const QModelIndex iTarget = rowHandleIndex(s->tableViewModel, i, parent);

        if (!iTarget.isValid())
        {
            continue;
        }

        const QModelIndex iSource = toSource(iTarget);

        if (!iSource.isValid())
        {
            continue;
        }

        if (s->imageFilterSelectionModel->isSelected(iSource))
        {
            const qlonglong id = s->tableViewModel->imageId(iTarget);

            if (id > 0)
            {
                d->pendingInsertedIds.append(id);
            }
        }
    }

    if (!d->pendingInsertedSyncScheduled)
    {
        d->pendingInsertedSyncScheduled = true;

        QTimer::singleShot(0, this, SLOT(slotSyncPendingInsertedRows()));
    }
}

void Digikam::TableViewSelectionModelSyncer::slotSyncPendingInsertedRows()
{
    // Resetting pendingInsertedSyncScheduled on a model reset does not cancel
    // an already-queued invocation of this slot; after a reset it still runs,
    // but applies nothing (the pending ids were folded into the snapshot) and
    // the current-index transfer below re-reads the source state at run time.

    d->pendingInsertedSyncScheduled = false;

    if (!s->isActive)
    {
        d->pendingInsertedIds.clear();
        return;
    }

    const QList<qlonglong> ids = d->pendingInsertedIds;
    d->pendingInsertedIds.clear();

    d->syncing = true;

    if (!ids.isEmpty())
    {
        const QSet<qlonglong> idSet(ids.constBegin(), ids.constEnd());
        const QMap<QModelIndex, QList<int> > targetRows = rowsMatchingImageIds(s->tableViewModel, idSet,
                                            [this](const QModelIndex& index) { return s->tableViewModel->imageId(index); });

        const QItemSelection targetSelection = rowsToItemSelection(s->tableViewModel, targetRows);
        s->tableViewSelectionModel->select(targetSelection, QItemSelectionModel::Select);
    }

    // also transfer the current index if necessary

    const QModelIndex sourceCurrentIndex = s->imageFilterSelectionModel->currentIndex();
    const QModelIndex targetIndexCurrent = toTarget(sourceCurrentIndex);
    s->tableViewSelectionModel->setCurrentIndex(targetIndexCurrent, QItemSelectionModel::NoUpdate);

    d->syncing = false;
}

} // namespace Digikam

#include "moc_tableview_selection_model_syncer.cpp"
