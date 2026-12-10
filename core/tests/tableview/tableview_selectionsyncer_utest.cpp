/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-04
 * Description : unit test for the table-view selection syncer's restore
 *               of the saved selection after a table-view model reset
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

// Qt includes

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QItemSelectionModel>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

// C++ includes

#include <algorithm>
#include <functional>

// Local includes

#include "digikam_debug.h"

#include "albummanager.h"
#include "collectionlocation.h"
#include "collectionmanager.h"
#include "coredb.h"
#include "coredbaccess.h"
#include "dbengineparameters.h"
#include "facedbaccess.h"
#include "itemfiltermodel.h"
#include "itemmodel.h"
#include "scancontroller.h"
#include "similaritydbaccess.h"
#include "tableview.h"
#include "tableview_columnfactory.h"
#include "tableview_model.h"
#include "tableview_selection_model_syncer.h"
#include "tableview_shared.h"
#include "thumbnailsize.h"
#include "thumbsdbaccess.h"

using namespace Digikam;

// TableView's widget chain is not built into this test, but the thumbnail
// column unit calls getThumbnailSize(); provide the one symbol it needs.
// If tableview.cpp is ever linked into this test, remove this definition:
// the duplicate symbol will fail the build.

namespace Digikam
{

ThumbnailSize TableView::getThumbnailSize() const
{
    return ThumbnailSize();
}

} // namespace Digikam

namespace
{

// id getter for the rowsMatchingImageIds direct tests: the QStandardItemModel
// mimic keeps image ids in Qt::UserRole of the row-handle cells

qlonglong userRoleImageId(const QModelIndex& index)
{
    return index.data(Qt::UserRole).toLongLong();
}

// counts the model-entry calls the id walk could make: an empty id set must
// not touch the model at all
class CountingModel : public QStandardItemModel
{
public:

    using QStandardItemModel::QStandardItemModel;

    mutable int rowCountCalls     = 0;
    mutable int hasChildrenCalls  = 0;
    mutable int indexCalls        = 0;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override
    {
        ++rowCountCalls;

        return QStandardItemModel::rowCount(parent);
    }

    bool hasChildren(const QModelIndex& parent = QModelIndex()) const override
    {
        ++hasChildrenCalls;

        return QStandardItemModel::hasChildren(parent);
    }

    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override
    {
        ++indexCalls;

        return QStandardItemModel::index(row, column, parent);
    }
};

} // namespace

class TableViewSelectionSyncerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();

    void init();
    void cleanup();

    void restoreDeliversSelectionInOneSelectCallPerModel();
    void restoreSelectsAllSavedIdsOnBothModels();
    void restoreMergesConsecutiveRowsIntoSingleRange();
    void restoreRestoresCurrentImageId();
    void resetWithEmptySavedSelectionIssuesNoSelectCalls();

    void sourceCurrentChangeWithoutSelectionSelectsWholeTargetRow();
    void resetAfterSourceCurrentTransferRestoresSelectedRow();
    void selectRowAndSetCurrentIndexClearsAndSelectsWholeRow();
    void selectRowAndSetCurrentIndexEmitsOnlyWholeRowSelections();
    void selectRowAndSetCurrentIndexEmitsWholeRowDeselections();

    void sourceSelectionMapsAllSelectedRowsToTarget();
    void sourceSelectionMapsToTargetInMergedRanges();
    void targetSelectionMapsToSourceInMergedRanges();

    void insertedSelectedRowsAreSyncedInOneSelectCall();
    void pendingInsertedIdsAreFoldedIntoTheResetSnapshot();
    void laterInsertionBurstIsSyncedInOneSelectCallAgain();
    void insertedRowsWithoutSourceSelectionIssueNoSelectCalls();

    void restoreSkipsSavedIdsMissingFromRebuiltModel();
    void restoreDoesNotSetCurrentToMissingSavedId();
    void duplicatePendingIdIsRestoredOnce();
    void snapshotIgnoresSelectionsThatDoNotCoverColumnZero();

    void rowsToItemSelectionMergesConsecutiveRowsIntoOneRange();
    void rowsToItemSelectionKeepsParentsSeparate();
    void rowsToItemSelectionReturnsEmptySelectionForDegenerateInput();

    void rowsMatchingImageIdsReturnsRowsForMatchingIds();
    void rowsMatchingImageIdsSkipsIdsNotInTheModel();
    void rowsMatchingImageIdsReturnsEmptyMapForDegenerateInput();
    void rowsMatchingImageIdsDoesNotTouchTheModelForAnEmptySet();
    void rowsMatchingImageIdsEmptySetSkipsEveryModelCall();
    void rowsMatchingImageIdsKeepsParentsSeparate();

    void rangeCoversColumnZeroFiltersOnColumnZero();
    void selectionRowCountCountsFragmentedWholeRowSelection();
    void selectionRowCountMatchesSelectedRowsOnWholeRowSelection();
    void selectionRowCountSkipsRangesNotCoveringColumnZero();
    void selectionRowCountCountsColumnZeroOnlyRange();
    void selectionRowCountReturnsZeroForDegenerateInput();
    void selectionRowCountDoesNotDoubleCountOverlappingSelects();

    void restoreUnderGroupingKeepsChildrenUnderTheirLeader();

private:

    // Runs an event loop until condition() holds, driven by sender's signal.
    // The watchdog only bounds failure; the success path is signal-driven
    // and never waits on it.

    template <typename Sender, typename Signal>
    bool waitForSignal(Sender* const sender, Signal signal, const std::function<bool()>& condition)
    {
        QEventLoop loop;
        QTimer    watchdog;
        watchdog.setSingleShot(true);

        bool met = false;

        auto check = [&]()
        {
            if (condition())
            {
                met = true;
                loop.quit();
            }
        };

        connect(sender, signal, &loop, check);
        connect(&watchdog, &QTimer::timeout, &loop, &QEventLoop::quit);

        check();

        if (!met)
        {
            watchdog.start(5000);
            loop.exec();
        }

        return met;
    }

    QList<ItemInfo> infosForIds() const;
    void            selectRows(const QList<int>& rows, const int currentRow);
    void            resetTableViewModelAndWaitForRestore(const int expectedSelectedRows);
    void            resetWithOneImageRemovedAndWaitForRestore(const qlonglong removedId, const int expectedSelectedRows);

    void             selectSourceImageIdsSilently(const QList<qlonglong>& ids);
    void             emitTargetRowsInserted(const int firstRow, const int lastRow);
    QList<qlonglong> selectedTargetImageIds() const;

private:

    QTemporaryDir m_dir;
    QList<qlonglong> m_imageIds;

    // number of selectionChanged emissions that deliver a selection, i.e. the
    // select() calls; deselect-only emissions are not counted

    int m_targetSelectCalls = 0;
    int m_sourceSelectCalls = 0;

    QScopedPointer<TableViewShared>               m_shared;
    QScopedPointer<ItemModel>                     m_imageModel;
    QScopedPointer<ItemFilterModel>               m_filterModel;
    QScopedPointer<TableViewColumnFactory>        m_columnFactory;
    QScopedPointer<TableViewModel>                m_tableViewModel;
    QScopedPointer<QItemSelectionModel>           m_targetSelection;
    QScopedPointer<QItemSelectionModel>           m_sourceSelection;
    QScopedPointer<TableViewSelectionModelSyncer> m_syncer;
};

void TableViewSelectionSyncerTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());

    const QString collection = m_dir.filePath(QLatin1String("collection"));
    QVERIFY(QDir().mkpath(collection));

    const auto params = DbEngineParameters::parametersForSQLiteDefaultFile(m_dir.path());
    QVERIFY(AlbumManager::instance()->setDatabase(params, false, collection));
    AlbumManager::instance()->startScan();

    const auto location = CollectionManager::instance()->locationForAlbumRootPath(collection);
    QVERIFY(!location.isNull());

    CoreDbAccess access;
    const int album = access.db()->addAlbum(location.id(), QLatin1String("/Test"), QString(), QDate(), QString());
    QVERIFY(album > 0);

    // file names sort in insertion order, so table-view row i holds m_imageIds[i];
    // rows 10 and up stay unused by the restore tests and serve the insertion
    // tests as the rows of a simulated incremental fill

    for (int i = 1 ; i <= 16 ; ++i)
    {
        const QString name = QStringLiteral("img%1.jpg").arg(i, 4, 10, QLatin1Char('0'));
        const qlonglong id = access.db()->addItem(album, name, DatabaseItem::Visible, DatabaseItem::Image,
                                                  QDateTime::currentDateTime(), 1, QString());
        QVERIFY(id > 0);

        m_imageIds << id;
    }
}

void TableViewSelectionSyncerTest::cleanupTestCase()
{
    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();
    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();
    SimilarityDbAccess::cleanUpDatabase();
}

void TableViewSelectionSyncerTest::init()
{
    m_shared.reset(new TableViewShared());

    m_imageModel.reset(new ItemModel());
    m_filterModel.reset(new ItemFilterModel());
    m_filterModel->setSourceItemModel(m_imageModel.data());

    m_shared->imageModel       = m_imageModel.data();
    m_shared->imageFilterModel = m_filterModel.data();
    m_shared->isActive         = true;

    m_columnFactory.reset(new TableViewColumnFactory(m_shared.data(), nullptr));
    m_shared->columnFactory = m_columnFactory.data();

    m_tableViewModel.reset(new TableViewModel(m_shared.data()));
    m_shared->tableViewModel = m_tableViewModel.data();

    m_tableViewModel->addColumnAt(TableViewColumnDescription(QLatin1String("filename"), QStringLiteral("Filename")));
    m_tableViewModel->addColumnAt(TableViewColumnDescription(QLatin1String("filesize"), QStringLiteral("Size")));

    m_targetSelection.reset(new QItemSelectionModel(m_tableViewModel.data()));
    m_sourceSelection.reset(new QItemSelectionModel(m_filterModel.data()));

    m_shared->tableViewSelectionModel   = m_targetSelection.data();
    m_shared->imageFilterSelectionModel = m_sourceSelection.data();

    m_syncer.reset(new TableViewSelectionModelSyncer(m_shared.data()));

    connect(m_targetSelection.data(), &QItemSelectionModel::selectionChanged, this,
            [this](const QItemSelection& selected, const QItemSelection&)
    {
        if (!selected.isEmpty())
        {
            ++m_targetSelectCalls;
        }
    });

    connect(m_sourceSelection.data(), &QItemSelectionModel::selectionChanged, this,
            [this](const QItemSelection& selected, const QItemSelection&)
    {
        if (!selected.isEmpty())
        {
            ++m_sourceSelectCalls;
        }
    });

    m_imageModel->addItemInfosSynchronously(infosForIds());

    // the filter model is the source model's preprocessor and re-publishes
    // added infos through the event loop; wait for the rowsInserted signal

    QVERIFY(waitForSignal(static_cast<QAbstractItemModel*>(m_imageModel.data()), &QAbstractItemModel::rowsInserted,
                          [this]() { return (m_imageModel->rowCount(QModelIndex()) == int(m_imageIds.count())); }));

    QCOMPARE(m_tableViewModel->rowCount(QModelIndex()), int(m_imageIds.count()));
    QCOMPARE(m_filterModel->rowCount(QModelIndex()), int(m_imageIds.count()));

    // drain everything still queued, so each test starts from an idle loop

    QCoreApplication::processEvents();
}

void TableViewSelectionSyncerTest::cleanup()
{
    m_syncer.reset();
    m_sourceSelection.reset();
    m_targetSelection.reset();
    m_tableViewModel.reset();
    m_columnFactory.reset();
    m_filterModel.reset();
    m_imageModel.reset();
    m_shared.reset();
}

QList<ItemInfo> TableViewSelectionSyncerTest::infosForIds() const
{
    QList<ItemInfo> infos;

    for (const qlonglong id : std::as_const(m_imageIds))
    {
        infos << ItemInfo(id);
    }

    return infos;
}

void TableViewSelectionSyncerTest::selectRows(const QList<int>& rows, const int currentRow)
{
    const int lastColumn = m_tableViewModel->columnCount(QModelIndex()) - 1;

    QItemSelection selection;

    for (const int row : rows)
    {
        selection.append(QItemSelectionRange(m_tableViewModel->index(row, 0),
                                              m_tableViewModel->index(row, lastColumn)));
    }

    m_targetSelection->select(selection, QItemSelectionModel::Select);
    m_targetSelection->setCurrentIndex(m_tableViewModel->index(currentRow, 0), QItemSelectionModel::NoUpdate);
}

void TableViewSelectionSyncerTest::resetTableViewModelAndWaitForRestore(
                                                                         const int expectedSelectedRows)
{
    // Repopulate the table-view model with notifications, the way a MIME filter
    // change does. modelAboutToBeReset makes the syncer save the selected image
    // ids, modelReset queues their restore, and the restore is the only event
    // still pending when this call returns.

    QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "slotPopulateModelWithNotifications",
                                      Qt::DirectConnection));

    // emissions from the reset itself are not part of the restore

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this, expectedSelectedRows]()
    {
        return (m_targetSelection->selectedRows(0).count() == expectedSelectedRows);
    }));

    QVERIFY(waitForSignal(m_sourceSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this, expectedSelectedRows]()
    {
        return (m_sourceSelection->selectedRows(0).count() == expectedSelectedRows);
    }));
}

void TableViewSelectionSyncerTest::restoreDeliversSelectionInOneSelectCallPerModel()
{
    const QList<int> rows = {0, 1, 2, 3, 4, 5, 6, 7};
    selectRows(rows, 2);

    QCOMPARE(m_targetSelection->selectedRows(0).count(), rows.count());

    resetTableViewModelAndWaitForRestore(rows.count());

    // the whole saved selection is restored with one select() call per model;
    // selecting per saved id issues one select() per id, and every emission
    // makes the connected handlers walk the complete selection (quadratic on
    // large selections)

    QCOMPARE(m_targetSelectCalls, 1);
    QCOMPARE(m_sourceSelectCalls, 1);
}

void TableViewSelectionSyncerTest::restoreSelectsAllSavedIdsOnBothModels()
{
    const QList<int> rows = {0, 1, 2, 3, 4, 5, 6, 7};
    selectRows(rows, 2);

    resetTableViewModelAndWaitForRestore(rows.count());

    QList<qlonglong> expected;

    for (const int row : rows)
    {
        expected << m_imageIds.at(row);
    }

    std::sort(expected.begin(), expected.end());

    QList<qlonglong> targetIds;

    for (const QModelIndex& idx : m_targetSelection->selectedRows(0))
    {
        targetIds << m_tableViewModel->imageId(idx);
    }

    std::sort(targetIds.begin(), targetIds.end());
    QCOMPARE(targetIds, expected);

    QList<qlonglong> sourceIds;

    for (const QModelIndex& idx : m_sourceSelection->selectedRows(0))
    {
        sourceIds << m_filterModel->imageId(idx);
    }

    std::sort(sourceIds.begin(), sourceIds.end());
    QCOMPARE(sourceIds, expected);
}

void TableViewSelectionSyncerTest::restoreMergesConsecutiveRowsIntoSingleRange()
{
    // two groups of consecutive rows: 0-2 and 5-7

    const QList<int> rows = {0, 1, 2, 5, 6, 7};
    selectRows(rows, 0);

    resetTableViewModelAndWaitForRestore(rows.count());

    QCOMPARE(m_targetSelection->selection().count(), 2);
}

void TableViewSelectionSyncerTest::restoreRestoresCurrentImageId()
{
    const QList<int> rows = {0, 1, 2, 3};
    selectRows(rows, 2);

    resetTableViewModelAndWaitForRestore(rows.count());

    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->currentIndex()), m_imageIds.at(2));
}

void TableViewSelectionSyncerTest::resetWithEmptySavedSelectionIssuesNoSelectCalls()
{
    // nothing selected, only a current index

    m_targetSelection->setCurrentIndex(m_tableViewModel->index(2, 0), QItemSelectionModel::NoUpdate);

    QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "slotPopulateModelWithNotifications",
                                      Qt::DirectConnection));

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    // the queued restore is the only pending event; drain the loop so it has run

    QCoreApplication::processEvents();

    QCOMPARE(m_targetSelectCalls, 0);
    QCOMPARE(m_sourceSelectCalls, 0);
}

void TableViewSelectionSyncerTest::sourceCurrentChangeWithoutSelectionSelectsWholeTargetRow()
{
    // a current change without a selection change must still select the whole row

    m_sourceSelection->setCurrentIndex(m_filterModel->index(5, 0), QItemSelectionModel::NoUpdate);

    QCOMPARE(m_targetSelection->selectedRows(0).count(), 1);
    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->selectedRows(0).first()), m_imageIds.at(5));
}

void TableViewSelectionSyncerTest::resetAfterSourceCurrentTransferRestoresSelectedRow()
{
    // pinned under either snapshot variant: selectedIndexes()+column-0 or selectedRows(0)

    m_sourceSelection->setCurrentIndex(m_filterModel->index(5, 0), QItemSelectionModel::NoUpdate);

    resetTableViewModelAndWaitForRestore(1);

    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->selectedRows(0).first()), m_imageIds.at(5));
}

void TableViewSelectionSyncerTest::selectRowAndSetCurrentIndexClearsAndSelectsWholeRow()
{
    // the exact ClearAndSelect call TableView::slotSetCurrentWhenAvailable makes

    selectRows({0, 1, 2}, 0);

    QCOMPARE(m_targetSelection->selectedRows(0).count(), 3);

    m_syncer->selectRowAndSetCurrentIndex(m_tableViewModel->index(7, 0), QItemSelectionModel::ClearAndSelect);

    QCOMPARE(m_targetSelection->selectedRows(0).count(), 1);
    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->selectedRows(0).first()), m_imageIds.at(7));
    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->currentIndex()), m_imageIds.at(7));
}

void TableViewSelectionSyncerTest::selectRowAndSetCurrentIndexEmitsOnlyWholeRowSelections()
{
    // Qt's setCurrentIndex with a Select command selects only the passed cell
    // and emits selectionChanged before any row extension could run; the
    // helper must emit whole-row selections only, in one emission, so
    // selectionChanged handlers (e.g. the selection count) never observe a
    // bare column-0 cell

    selectRows({0, 1, 2}, 0);

    const int lastColumn = m_tableViewModel->columnCount(QModelIndex()) - 1;

    int  emissions   = 0;
    bool allWholeRow = true;

    connect(m_targetSelection.data(), &QItemSelectionModel::selectionChanged, this,
            [&](const QItemSelection& selected, const QItemSelection&)
    {
        ++emissions;

        for (const QItemSelectionRange& range : selected)
        {
            if ((range.left() != 0) || (range.right() != lastColumn))
            {
                allWholeRow = false;
            }
        }
    });

    m_syncer->selectRowAndSetCurrentIndex(m_tableViewModel->index(7, 0), QItemSelectionModel::ClearAndSelect);

    QVERIFY(allWholeRow);
    QCOMPARE(emissions, 1);
}

void TableViewSelectionSyncerTest::selectRowAndSetCurrentIndexEmitsWholeRowDeselections()
{
    // the Clear part of ClearAndSelect re-emits the old selection as
    // deselected; those ranges must be whole-row too, so handlers never see
    // a partial range on either side of the emission

    selectRows({0, 1, 2}, 0);

    const int lastColumn = m_tableViewModel->columnCount(QModelIndex()) - 1;

    bool allWholeRow = true;

    connect(m_targetSelection.data(), &QItemSelectionModel::selectionChanged, this,
            [&](const QItemSelection&, const QItemSelection& deselected)
    {
        for (const QItemSelectionRange& range : deselected)
        {
            if ((range.left() != 0) || (range.right() != lastColumn))
            {
                allWholeRow = false;
            }
        }
    });

    m_syncer->selectRowAndSetCurrentIndex(m_tableViewModel->index(7, 0), QItemSelectionModel::ClearAndSelect);

    QVERIFY(allWholeRow);
}

void TableViewSelectionSyncerTest::sourceSelectionMapsAllSelectedRowsToTarget()
{
    // pin the contract, not the implementation: every source-selected row
    // reaches the target, however fragmented the incoming selection is

    QItemSelection selection;

    for (const int row : {0, 1, 2, 5, 6, 7})
    {
        selection.append(QItemSelectionRange(m_filterModel->index(row, 0)));
    }

    m_sourceSelection->select(selection, QItemSelectionModel::Select);

    QList<qlonglong> expected;

    for (const int row : {0, 1, 2, 5, 6, 7})
    {
        expected << m_imageIds.at(row);
    }

    std::sort(expected.begin(), expected.end());

    QCOMPARE(selectedTargetImageIds(), expected);
}

void TableViewSelectionSyncerTest::sourceSelectionMapsToTargetInMergedRanges()
{
    // six single-cell ranges in, two merged whole-row ranges out (rows 0-2, 5-7)

    QItemSelection selection;

    for (const int row : {0, 1, 2, 5, 6, 7})
    {
        selection.append(QItemSelectionRange(m_filterModel->index(row, 0)));
    }

    m_sourceSelection->select(selection, QItemSelectionModel::Select);

    QCOMPARE(m_targetSelection->selection().count(), 2);
}

void TableViewSelectionSyncerTest::targetSelectionMapsToSourceInMergedRanges()
{
    // one whole-row range per row in, two merged single-cell ranges out
    // (rows 0-2 and 5-7). No current index is set: the current transfer
    // selects the current cell on the source, and Qt splits rather than
    // absorbs that overlap, which would add a range of its own

    const int lastColumn = m_tableViewModel->columnCount(QModelIndex()) - 1;

    QItemSelection selection;

    for (const int row : {0, 1, 2, 5, 6, 7})
    {
        selection.append(QItemSelectionRange(m_tableViewModel->index(row, 0),
                                              m_tableViewModel->index(row, lastColumn)));
    }

    m_targetSelection->select(selection, QItemSelectionModel::Select);

    QCOMPARE(m_sourceSelection->selection().count(), 2);
}

void TableViewSelectionSyncerTest::selectSourceImageIdsSilently(const QList<qlonglong>& ids)
{
    // Select on the source selection model without letting the syncer mirror
    // it to the target: the state mid-refill, where the source selection
    // already covers the inserted rows while the target has not synced them yet.
    // A real insertion can never be source-selected (QItemSelectionModel does
    // not extend ranges over inserted rows), and a no-op select() emits no
    // selectionChanged, so the target must start empty for the batched sync to
    // be observable as exactly one emission.

    const QSignalBlocker blocker(m_sourceSelection.data());

    QItemSelection selection;

    for (const qlonglong id : ids)
    {
        const QModelIndex sourceIndex = m_filterModel->indexForImageId(id);
        QVERIFY(sourceIndex.isValid());

        selection.append(QItemSelectionRange(sourceIndex));
    }

    m_sourceSelection->select(selection, QItemSelectionModel::Select);
}

void TableViewSelectionSyncerTest::emitTargetRowsInserted(const int firstRow, const int lastRow)
{
    // Emit the table-view model's rowsInserted signal one row at a time, the
    // way the incremental fill does, so the syncer sees one burst per row.
    // No rows are actually inserted, so a selected range at or after firstRow
    // would be shifted by the selection model; the tests keep their selections
    // away from the emitted rows.

    for (int row = firstRow ; row <= lastRow ; ++row)
    {
        QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "rowsInserted",
                                          Qt::DirectConnection,
                                          Q_ARG(QModelIndex, QModelIndex()),
                                          Q_ARG(int, row),
                                          Q_ARG(int, row)));
    }
}

QList<qlonglong> TableViewSelectionSyncerTest::selectedTargetImageIds() const
{
    QList<qlonglong> ids;

    for (const QModelIndex& idx : m_targetSelection->selectedRows(0))
    {
        ids << m_tableViewModel->imageId(idx);
    }

    std::sort(ids.begin(), ids.end());

    return ids;
}

void TableViewSelectionSyncerTest::insertedSelectedRowsAreSyncedInOneSelectCall()
{
    // rows 10-12 play the rows of an incremental fill

    const QList<qlonglong> insertedIds = m_imageIds.mid(10, 3);

    selectSourceImageIdsSilently(insertedIds);

    // a current index on the source, transferred by the queued sync

    {
        const QSignalBlocker blocker(m_sourceSelection.data());
        m_sourceSelection->setCurrentIndex(m_filterModel->index(5, 0), QItemSelectionModel::NoUpdate);
    }

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    emitTargetRowsInserted(10, 12);

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this]() { return (m_targetSelection->selectedRows(0).count() == 3); }));

    // the whole burst is applied with one select() call; selecting per inserted
    // row issues one select() per row, and every emission makes the connected
    // handlers walk the complete selection (quadratic on large selections)

    QCOMPARE(m_targetSelectCalls, 1);

    QList<qlonglong> expected = insertedIds;
    std::sort(expected.begin(), expected.end());

    QCOMPARE(selectedTargetImageIds(), expected);

    // the queued sync also transfers the current index once per burst

    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->currentIndex()), m_imageIds.at(5));
}

void TableViewSelectionSyncerTest::pendingInsertedIdsAreFoldedIntoTheResetSnapshot()
{
    // a selection present before the burst, so the reset snapshot is non-empty
    // and the restore would wipe anything a stale sync applied before it

    selectRows({0, 1, 2}, 0);

    const QList<qlonglong> insertedIds = m_imageIds.mid(10, 3);

    selectSourceImageIdsSilently(insertedIds);

    // the burst records the pending ids and queues the batched sync, which has
    // not run yet when the reset arrives

    emitTargetRowsInserted(10, 12);

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "slotPopulateModelWithNotifications",
                                      Qt::DirectConnection));

    // the pending ids joined the snapshot, so the restore still selects them
    // together with the previously selected rows

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this]() { return (m_targetSelection->selectedRows(0).count() == 6); }));

    QCOMPARE(m_targetSelectCalls, 1);

    QList<qlonglong> expected = m_imageIds.mid(0, 3) + insertedIds;
    std::sort(expected.begin(), expected.end());

    QCOMPARE(selectedTargetImageIds(), expected);
}

void TableViewSelectionSyncerTest::laterInsertionBurstIsSyncedInOneSelectCallAgain()
{
    const QList<qlonglong> insertedIds = m_imageIds.mid(10, 3);

    selectSourceImageIdsSilently(insertedIds);

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    emitTargetRowsInserted(10, 12);

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this]() { return (m_targetSelection->selectedRows(0).count() == 3); }));

    QCOMPARE(m_targetSelectCalls, 1);

    // a later burst, after the queued sync ran, must be scheduled and applied
    // in one select() call again

    const QList<qlonglong> moreIds = m_imageIds.mid(13, 2);

    selectSourceImageIdsSilently(moreIds);

    m_targetSelectCalls = 0;

    emitTargetRowsInserted(13, 14);

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this]() { return (m_targetSelection->selectedRows(0).count() == 5); }));

    QCOMPARE(m_targetSelectCalls, 1);
}

void TableViewSelectionSyncerTest::insertedRowsWithoutSourceSelectionIssueNoSelectCalls()
{
    // nothing selected on the source, so nothing may be synced to the target;
    // the current index set here is transferred by the queued sync, proving it ran

    {
        const QSignalBlocker blocker(m_sourceSelection.data());
        m_sourceSelection->setCurrentIndex(m_filterModel->index(3, 0), QItemSelectionModel::NoUpdate);
    }

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    emitTargetRowsInserted(10, 11);

    // drain the loop so the queued sync has run

    QCoreApplication::processEvents();

    QCOMPARE(m_targetSelectCalls, 0);
    QCOMPARE(m_targetSelection->selectedRows(0).count(), 0);
    QCOMPARE(m_tableViewModel->imageId(m_targetSelection->currentIndex()), m_imageIds.at(3));
}

void TableViewSelectionSyncerTest::resetWithOneImageRemovedAndWaitForRestore(
                                                                            const qlonglong removedId,
                                                                            const int expectedSelectedRows)
{
    // Remove one image from the source model without notifications, so the
    // table-view model keeps its stale rows and full selection; repopulating
    // then snapshots the selection including the removed id while the rebuilt
    // model drops it, and the restore must skip it.

    {
        const QSignalBlocker blocker(m_imageModel.data());
        m_imageModel->removeItemInfos(QList<ItemInfo>() << ItemInfo(removedId));
    }

    QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "slotPopulateModelWithNotifications",
                                      Qt::DirectConnection));

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this, expectedSelectedRows]()
    {
        return (m_targetSelection->selectedRows(0).count() == expectedSelectedRows);
    }));

    // drain the source-side restore and any stale queued sync

    QCoreApplication::processEvents();
}

void TableViewSelectionSyncerTest::restoreSkipsSavedIdsMissingFromRebuiltModel()
{
    // row 7 is removed from the rebuild, so its saved id must be skipped

    const QList<int> rows = {0, 1, 2, 7};
    selectRows(rows, 7);

    resetWithOneImageRemovedAndWaitForRestore(m_imageIds.at(7), 3);

    QList<qlonglong> expected;

    for (const int row : {0, 1, 2})
    {
        expected << m_imageIds.at(row);
    }

    std::sort(expected.begin(), expected.end());

    QCOMPARE(selectedTargetImageIds(), expected);
}

void TableViewSelectionSyncerTest::restoreDoesNotSetCurrentToMissingSavedId()
{
    // the current index is row 7, whose id is removed from the rebuild

    const QList<int> rows = {0, 1, 2, 7};
    selectRows(rows, 7);

    const qlonglong removedId = m_imageIds.at(7);

    resetWithOneImageRemovedAndWaitForRestore(removedId, 3);

    QVERIFY(m_tableViewModel->imageId(m_targetSelection->currentIndex()) != removedId);
}

void TableViewSelectionSyncerTest::duplicatePendingIdIsRestoredOnce()
{
    selectRows({0, 1, 2}, 0);

    const qlonglong pendingId = m_imageIds.at(10);

    selectSourceImageIdsSilently(QList<qlonglong>() << pendingId);

    // the same inserted row seen twice records the pending id twice; the
    // folded snapshot then holds it twice and the restore must select it once

    emitTargetRowsInserted(10, 10);
    emitTargetRowsInserted(10, 10);

    m_targetSelectCalls = 0;
    m_sourceSelectCalls = 0;

    QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "slotPopulateModelWithNotifications",
                                      Qt::DirectConnection));

    QVERIFY(waitForSignal(m_targetSelection.data(), &QItemSelectionModel::selectionChanged,
                          [this]() { return (m_targetSelection->selectedRows(0).count() == 4); }));

    QList<qlonglong> expected = m_imageIds.mid(0, 3);
    expected << pendingId;
    std::sort(expected.begin(), expected.end());

    QCOMPARE(selectedTargetImageIds(), expected);
}

void TableViewSelectionSyncerTest::snapshotIgnoresSelectionsThatDoNotCoverColumnZero()
{
    // row 2 fully selected (both columns), row 5 only in column 1: only row
    // 2's id may enter the snapshot, with no duplicate from its second cell

    const int lastColumn = m_tableViewModel->columnCount(QModelIndex()) - 1;

    QItemSelection selection;
    selection.append(QItemSelectionRange(m_tableViewModel->index(2, 0), m_tableViewModel->index(2, lastColumn)));
    selection.append(QItemSelectionRange(m_tableViewModel->index(5, 1), m_tableViewModel->index(5, 1)));

    m_targetSelection->select(selection, QItemSelectionModel::Select);

    resetTableViewModelAndWaitForRestore(1);

    QCOMPARE(selectedTargetImageIds(), QList<qlonglong>() << m_imageIds.at(2));
}

void TableViewSelectionSyncerTest::rowsToItemSelectionMergesConsecutiveRowsIntoOneRange()
{
    QStandardItemModel model(6, 2);

    // unsorted rows with a duplicate

    const QMap<QModelIndex, QList<int> > rowsByParent{{QModelIndex(), QList<int>{3, 1, 2, 0, 4, 2}}};

    const QItemSelection selection = rowsToItemSelection(&model, rowsByParent);

    QCOMPARE(selection.count(), 1);

    const QItemSelectionRange range = selection.first();

    QCOMPARE(range.top(), 0);
    QCOMPARE(range.bottom(), 4);
    QCOMPARE(range.left(), 0);
    QCOMPARE(range.right(), 1);
}

void TableViewSelectionSyncerTest::rowsToItemSelectionKeepsParentsSeparate()
{
    QStandardItemModel model;
    model.setRowCount(3);
    model.setColumnCount(2);

    // a parent item with two child rows

    model.setItem(0, 0, new QStandardItem());
    QStandardItem* const parentItem = model.item(0, 0);
    parentItem->setColumnCount(2);

    for (int r = 0 ; r < 2 ; ++r)
    {
        QStandardItem* const child = new QStandardItem(QStringLiteral("child"));
        child->setColumnCount(2);
        parentItem->appendRow(child);
    }

    const QModelIndex parentIndex = model.index(0, 0);

    QMap<QModelIndex, QList<int> > rowsByParent;
    rowsByParent[QModelIndex()] << 0 << 1;
    rowsByParent[parentIndex]   << 0 << 1;

    const QItemSelection selection = rowsToItemSelection(&model, rowsByParent);

    QCOMPARE(selection.count(), 2);

    bool rootSeen  = false;
    bool childSeen = false;

    for (const QItemSelectionRange& range : std::as_const(selection))
    {
        QCOMPARE(range.top(), 0);
        QCOMPARE(range.bottom(), 1);

        if (!range.parent().isValid())
        {
            rootSeen = true;
        }
        else
        {
            QVERIFY(range.parent() == parentIndex);
            childSeen = true;
        }
    }

    QVERIFY(rootSeen);
    QVERIFY(childSeen);
}

void TableViewSelectionSyncerTest::rowsToItemSelectionReturnsEmptySelectionForDegenerateInput()
{
    QStandardItemModel model(3, 2);

    const QMap<QModelIndex, QList<int> > rows{{QModelIndex(), QList<int>{0, 1}}};

    QCOMPARE(rowsToItemSelection(&model, QMap<QModelIndex, QList<int> >()).count(), 0);
    QCOMPARE(rowsToItemSelection(nullptr, rows).count(), 0);

    // a model with zero columns has no last column to span

    QStandardItemModel zeroColumnModel;
    QCOMPARE(rowsToItemSelection(&zeroColumnModel, rows).count(), 0);
}

void TableViewSelectionSyncerTest::rowsMatchingImageIdsReturnsRowsForMatchingIds()
{
    QStandardItemModel model(6, 1);

    for (int row = 0 ; row < 6 ; ++row)
    {
        model.setData(model.index(row, 0), qlonglong(100 + row), Qt::UserRole);
    }

    // unsorted on purpose: the walk collects rows in model order

    const QSet<qlonglong> ids{102, 100, 104};

    const QMap<QModelIndex, QList<int> > rows = rowsMatchingImageIds(&model, ids, userRoleImageId);

    QCOMPARE(rows.count(), 1);
    QCOMPARE(rows.constBegin().key(), QModelIndex());
    QCOMPARE(rows.constBegin().value(), QList<int>({0, 2, 4}));
}

void TableViewSelectionSyncerTest::rowsMatchingImageIdsSkipsIdsNotInTheModel()
{
    QStandardItemModel model(3, 1);

    for (int row = 0 ; row < 3 ; ++row)
    {
        model.setData(model.index(row, 0), qlonglong(100 + row), Qt::UserRole);
    }

    const QMap<QModelIndex, QList<int> > rows = rowsMatchingImageIds(&model, QSet<qlonglong>{100, 999}, userRoleImageId);

    QCOMPARE(rows.count(), 1);
    QCOMPARE(rows.constBegin().value(), QList<int>({0}));
}

void TableViewSelectionSyncerTest::rowsMatchingImageIdsReturnsEmptyMapForDegenerateInput()
{
    QStandardItemModel model(3, 1);

    QVERIFY(rowsMatchingImageIds(&model, QSet<qlonglong>(), userRoleImageId).isEmpty());
    QVERIFY(rowsMatchingImageIds(static_cast<QStandardItemModel*>(nullptr), QSet<qlonglong>{100}, userRoleImageId).isEmpty());
}

void TableViewSelectionSyncerTest::rowsMatchingImageIdsDoesNotTouchTheModelForAnEmptySet()
{
    CountingModel model(100, 1);

    rowsMatchingImageIds(&model, QSet<qlonglong>(), userRoleImageId);

    QCOMPARE(model.rowCountCalls, 0);
}

void TableViewSelectionSyncerTest::rowsMatchingImageIdsEmptySetSkipsEveryModelCall()
{
    CountingModel model(100, 1);

    rowsMatchingImageIds(&model, QSet<qlonglong>(), userRoleImageId);

    QCOMPARE(model.hasChildrenCalls, 0);
    QCOMPARE(model.indexCalls, 0);
}

void TableViewSelectionSyncerTest::rowsMatchingImageIdsKeepsParentsSeparate()
{
    QStandardItemModel model;
    model.setRowCount(3);
    model.setColumnCount(1);

    // root rows 0-2 hold ids 100-102; root row 0 is also a parent of two
    // children holding ids 103-104

    for (int row = 0 ; row < 3 ; ++row)
    {
        QStandardItem* const item = new QStandardItem();
        item->setData(qlonglong(100 + row), Qt::UserRole);
        model.setItem(row, 0, item);
    }

    QStandardItem* const parentItem = model.item(0, 0);

    for (int r = 0 ; r < 2 ; ++r)
    {
        QStandardItem* const child = new QStandardItem();
        child->setData(qlonglong(103 + r), Qt::UserRole);
        parentItem->appendRow(child);
    }

    const QModelIndex parentIndex = model.index(0, 0);

    const QMap<QModelIndex, QList<int> > rows = rowsMatchingImageIds(&model, QSet<qlonglong>{100, 102, 103, 104}, userRoleImageId);

    QCOMPARE(rows.count(), 2);
    QCOMPARE(rows.value(QModelIndex()), QList<int>({0, 2}));
    QCOMPARE(rows.value(parentIndex), QList<int>({0, 1}));
}

void TableViewSelectionSyncerTest::rangeCoversColumnZeroFiltersOnColumnZero()
{
    QStandardItemModel model(4, 3);

    QVERIFY(rangeCoversColumnZero(QItemSelectionRange(model.index(0, 0), model.index(2, 2))));
    QVERIFY(rangeCoversColumnZero(QItemSelectionRange(model.index(0, 0), model.index(2, 0))));
    QVERIFY(!rangeCoversColumnZero(QItemSelectionRange(model.index(1, 1), model.index(2, 2))));
}

void TableViewSelectionSyncerTest::selectionRowCountCountsFragmentedWholeRowSelection()
{
    QStandardItemModel model(10, 2);
    QItemSelectionModel selectionModel(&model);

    QItemSelection selection;

    for (const int row : {0, 1, 2, 5, 6, 7})
    {
        selection.append(QItemSelectionRange(model.index(row, 0), model.index(row, 1)));
    }

    selectionModel.select(selection, QItemSelectionModel::Select);

    QCOMPARE(selectionRowCount(&selectionModel), 6);
}

void TableViewSelectionSyncerTest::selectionRowCountMatchesSelectedRowsOnWholeRowSelection()
{
    // on whole-row selections the range sum must equal what selectedRows(0)
    // counted before, so numberOfSelectedItems() keeps its value

    QStandardItemModel model(10, 2);
    QItemSelectionModel selectionModel(&model);

    QItemSelection selection;

    for (const int row : {0, 1, 2, 5, 6, 7})
    {
        selection.append(QItemSelectionRange(model.index(row, 0), model.index(row, 1)));
    }

    selectionModel.select(selection, QItemSelectionModel::Select);

    QCOMPARE(selectionRowCount(&selectionModel), selectionModel.selectedRows(0).count());
}

void TableViewSelectionSyncerTest::selectionRowCountSkipsRangesNotCoveringColumnZero()
{
    QStandardItemModel model(6, 2);
    QItemSelectionModel selectionModel(&model);

    // row 3 selected in column 1 only

    selectionModel.select(QItemSelection(model.index(3, 1), model.index(3, 1)), QItemSelectionModel::Select);

    QCOMPARE(selectionRowCount(&selectionModel), 0);
}

void TableViewSelectionSyncerTest::selectionRowCountCountsColumnZeroOnlyRange()
{
    // a range covering column 0 counts all its rows even when the row is not
    // fully selected; the table view selects whole rows only, so this shape
    // cannot occur there, but the helper pins its own contract

    QStandardItemModel model(6, 2);
    QItemSelectionModel selectionModel(&model);

    selectionModel.select(QItemSelection(model.index(2, 0), model.index(4, 0)), QItemSelectionModel::Select);

    QCOMPARE(selectionRowCount(&selectionModel), 3);
}

void TableViewSelectionSyncerTest::selectionRowCountReturnsZeroForDegenerateInput()
{
    QStandardItemModel model(3, 2);
    QItemSelectionModel selectionModel(&model);

    QCOMPARE(selectionRowCount(&selectionModel), 0);
    QCOMPARE(selectionRowCount(nullptr), 0);
}

void TableViewSelectionSyncerTest::selectionRowCountDoesNotDoubleCountOverlappingSelects()
{
    QStandardItemModel model(8, 2);
    QItemSelectionModel selectionModel(&model);

    selectionModel.select(QItemSelection(model.index(0, 0), model.index(3, 1)), QItemSelectionModel::Select);
    selectionModel.select(QItemSelection(model.index(2, 0), model.index(5, 1)), QItemSelectionModel::Select);

    QCOMPARE(selectionRowCount(&selectionModel), 6);
}

void TableViewSelectionSyncerTest::restoreUnderGroupingKeepsChildrenUnderTheirLeader()
{
    // group ids 2 and 3 under id 1, then repopulate: id 1 becomes a root row
    // carrying id 2 and id 3 as children

    ItemInfo(m_imageIds.at(1)).addToGroup(ItemInfo(m_imageIds.at(0)));
    ItemInfo(m_imageIds.at(2)).addToGroup(ItemInfo(m_imageIds.at(0)));

    QVERIFY(QMetaObject::invokeMethod(m_tableViewModel.data(), "slotPopulateModelWithNotifications",
                                      Qt::DirectConnection));
    QCoreApplication::processEvents();

    const QModelIndex leader = m_tableViewModel->index(0, 0);

    QCOMPARE(m_tableViewModel->imageId(leader), m_imageIds.at(0));
    QCOMPARE(m_tableViewModel->rowCount(leader), 2);

    // select the leader, both children and the next root row

    const int lastColumn = m_tableViewModel->columnCount(QModelIndex()) - 1;

    QItemSelection selection;
    selection.append(QItemSelectionRange(m_tableViewModel->index(0, 0),          m_tableViewModel->index(0, lastColumn)));
    selection.append(QItemSelectionRange(m_tableViewModel->index(0, 0, leader), m_tableViewModel->index(0, lastColumn, leader)));
    selection.append(QItemSelectionRange(m_tableViewModel->index(1, 0, leader), m_tableViewModel->index(1, lastColumn, leader)));
    selection.append(QItemSelectionRange(m_tableViewModel->index(1, 0),          m_tableViewModel->index(1, lastColumn)));

    m_targetSelection->select(selection, QItemSelectionModel::Select);
    m_targetSelection->setCurrentIndex(m_tableViewModel->index(0, 0), QItemSelectionModel::NoUpdate);

    resetTableViewModelAndWaitForRestore(4);

    QList<qlonglong> expected;

    for (const int i : {0, 1, 2, 3})
    {
        expected << m_imageIds.at(i);
    }

    std::sort(expected.begin(), expected.end());
    QCOMPARE(selectedTargetImageIds(), expected);

    // the children must be restored under the leader, not at the root

    const QModelIndex restoredLeader = m_tableViewModel->index(0, 0);

    for (const QModelIndex& idx : m_targetSelection->selectedRows(0))
    {
        const qlonglong id = m_tableViewModel->imageId(idx);

        if ((id == m_imageIds.at(1)) || (id == m_imageIds.at(2)))
        {
            QCOMPARE(idx.parent(), restoredLeader);
        }
    }

    ItemInfo(m_imageIds.at(1)).removeFromGroup();
    ItemInfo(m_imageIds.at(2)).removeFromGroup();
}

QTEST_MAIN(TableViewSelectionSyncerTest)

#include "tableview_selectionsyncer_utest.moc"
