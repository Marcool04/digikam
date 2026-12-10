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

#include "albummanager_utest.h"

// Qt includes

#include <QDir>
#include <QDateTime>
#include <QComboBox>
#include <QList>
#include <QMetaObject>
#include <QScopeGuard>
#include <QSet>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStringList>
#include <QTabWidget>
#include <QTest>
#include <QTime>
#include <QTreeView>
#include <QWidget>

// KDE includes

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

// Local includes

#include "album.h"
#include "albumfiltermodel.h"
#include "albumhistory.h"
#include "albummanager.h"
#include "albummodel.h"
#include "coredb.h"
#include "coredbaccess.h"
#include "coredbbackend.h"
#include "coredbconstants.h"
#include "coredbsearchxml.h"
#include "dbengineparameters.h"
#include "digikam_debug.h"
#include "dtestdatadir.h"
#include "facedbaccess.h"
#include "imagequalitywidget.h"
#include "scancontroller.h"
#include "tagscache.h"
#include "thumbsdbaccess.h"

using namespace Digikam;

class VisibilityRecorder : public QObject
{
    Q_OBJECT

public:

    explicit VisibilityRecorder(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

    bool shown = false;

public Q_SLOTS:

    void record(bool v)
    {
        shown = shown || v;
    }
};

class EmissionRecorder : public QObject
{
    Q_OBJECT

public:

    explicit EmissionRecorder(QObject* const parent = nullptr)
        : QObject(parent)
    {
    }

    bool emitted = false;

public Q_SLOTS:

    void record()
    {
        emitted = true;
    }
};

QTEST_MAIN(TestAlbumManager)

namespace
{

QString minimalSearchQuery()
{
    SearchXmlWriter writer;
    writer.setFieldOperator(SearchXml::standardFieldOperator());
    writer.writeGroup();
    writer.writeField(QLatin1String("nottagged"), SearchXml::Equal);
    writer.finishField();
    writer.finishGroup();
    writer.finish();

    return writer.xml();
}

void connectHistorySlots(AlbumHistory* const history)
{
    const AlbumManager* const manager = AlbumManager::instance();

    QObject::connect(manager, SIGNAL(signalAlbumAboutToBeMoved(Album*)),
                     history, SLOT(slotAlbumAboutToBeMoved(Album*)));

    QObject::connect(manager, SIGNAL(signalAlbumAboutToBeDeleted(Album*)),
                     history, SLOT(slotAlbumAboutToBeDeleted(Album*)));

    QObject::connect(manager, SIGNAL(signalAlbumDeleted(Album*)),
                     history, SLOT(slotAlbumDeleted(Album*)));

    QObject::connect(manager, SIGNAL(signalAlbumHasBeenDeleted(Album*)),
                     history, SLOT(slotAlbumHasBeenDeleted(Album*)));

    QObject::connect(manager, SIGNAL(signalAlbumMoved(Album*)),
                     history, SLOT(slotAlbumMoved(Album*)));
}

bool hideDbTable(const QString& tableName)
{
    return (CoreDbAccess().backend()->execDirectSql(QLatin1String("ALTER TABLE ") + tableName
                                                    + QLatin1String(" RENAME TO ") + tableName + QLatin1String("HiddenByTest"))
                == BdEngineBackend::NoErrors);
}

bool restoreDbTable(const QString& tableName)
{
    return (CoreDbAccess().backend()->execDirectSql(QLatin1String("ALTER TABLE ") + tableName
                                                    + QLatin1String("HiddenByTest RENAME TO ") + tableName)
                == BdEngineBackend::NoErrors);
}

} // namespace

void TestAlbumManager::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);

    const QString suffix = QLatin1String("albummanager-utest-")
                         + QTime::currentTime().toString(QLatin1String("hhmmsszzz"));

    m_dbPath = QDir::temp().absoluteFilePath(suffix);

    QVERIFY2(!QDir::temp().exists(suffix), "Temporary database path already exists");

    QDir::temp().mkdir(suffix);

    qCDebug(DIGIKAM_TESTS_LOG) << "Using database path for test:" << m_dbPath;

    const QString filesPath = DTestDataDir::TestData(QString::fromUtf8("core/tests/database"))
                                     .root().path() + QLatin1Char('/');

    DbEngineParameters params;
    params.databaseType          = DbEngineParameters::SQLiteDatabaseType();
    params.setCoreDatabasePath(m_dbPath       + QLatin1String("/digikam-core-test.db"));
    params.setThumbsDatabasePath(m_dbPath     + QLatin1String("/digikam-thumbs-test.db"));
    params.setFaceDatabasePath(m_dbPath       + QLatin1String("/digikam-faces-test.db"));
    params.setSimilarityDatabasePath(m_dbPath + QLatin1String("/digikam-similarity-test.db"));
    params.legacyAndDefaultChecks();

    QVERIFY2(AlbumManager::instance()->setDatabase(params, false, filesPath),
             "Cannot initialize Sqlite database");

    ScanController::instance()->completeCollectionScan();

    // The scan below creates the root search album.

    QVERIFY(AlbumManager::instance()->findSAlbum(QLatin1String("PreScanSearch")) == nullptr);
    QVERIFY(AlbumManager::instance()->findSAlbumsBySearchType(DatabaseSearch::AdvancedSearch).isEmpty());
    QVERIFY(AlbumManager::instance()->createSAlbum(QLatin1String("PreScanSearch"),
                                                   DatabaseSearch::AdvancedSearch,
                                                   minimalSearchQuery())          == nullptr);

    AlbumManager::instance()->startScan();

    QVERIFY2(AlbumManager::instance()->findTAlbum(0) != nullptr,
             "Root tag album is missing after scan");

    QVERIFY2(AlbumManager::instance()->findSAlbum(QLatin1String("PreScanSearch")) == nullptr,
             "Pre-scan createSAlbum attempt left a search behind");
}

void TestAlbumManager::cleanupTestCase()
{
    if (!m_palbumFolderPath.isEmpty())
    {
        QDir dir(m_palbumFolderPath);
        dir.removeRecursively();
        m_palbumFolderPath.clear();
    }

    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();
    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();

    QDir dir(m_dbPath);
    dir.removeRecursively();
}

void TestAlbumManager::init()
{
    if (!m_palbumFolderPath.isEmpty())
    {
        QDir dir(m_palbumFolderPath);
        dir.removeRecursively();
        m_palbumFolderPath.clear();
    }

    AlbumManager::instance()->clearCurrentAlbums();

    const QByteArray testFunction(QTest::currentTestFunction());

    if (testFunction.startsWith("testImageQualityRestore") ||
        (testFunction == "testRecursiveTagCheckReachesGrandchild") ||
        (testFunction == "testNonRecursiveTagCheckLeavesGrandchildUnchecked"))
    {
        AlbumManager* const manager = AlbumManager::instance();
        QString error;
        m_checkStateParent = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("CheckStateParent"),
                                                   QString(), error);
        QVERIFY2(m_checkStateParent, qPrintable(error));
        TAlbum* const child = manager->createTAlbum(m_checkStateParent, QLatin1String("CheckStateChild"),
                                                    QString(), error);
        QVERIFY2(child, qPrintable(error));
        m_checkStateGrandchild = manager->createTAlbum(child, QLatin1String("CheckStateGrandchild"),
                                                       QString(), error);
        QVERIFY2(m_checkStateGrandchild, qPrintable(error));
    }
}

void TestAlbumManager::setupSelectedPhysicalAlbum()
{
    const DTestDataDir albumDir = DTestDataDir::TestData(QLatin1String("core/tests/database/testimages/a1"));
    QVERIFY2(albumDir.isValid(), "Test album data is missing");
    m_selectedPhysicalAlbum = AlbumManager::instance()->findPAlbum(QUrl::fromLocalFile(albumDir.root().path()));
    QVERIFY2(m_selectedPhysicalAlbum, "Could not find the test album");
    m_albumChild = AlbumManager::instance()->findPAlbum(QUrl::fromLocalFile(albumDir.root().path() +
                                                                           QLatin1String("/jpg")));
    QVERIFY2(m_albumChild, "Could not find the test album child");
}

void TestAlbumManager::cleanup()
{
    if (m_qualitySelectionPrepared)
    {
        KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"));

        for (const QString key : { QLatin1String("UseWholeAlbumsEntry"), QLatin1String("UseWholeTagsEntry") })
        {
            if (m_savedQualityBooleans.contains(key))
            {
                group.writeEntry(key, m_savedQualityBooleans.value(key));
            }
            else
            {
                group.deleteEntry(key);
            }
        }

        for (const QString key : { QLatin1String("TagComboBox-Checked"), QLatin1String("TagComboBox-PartiallyChecked"),
                                   QLatin1String("AlbumComboBox-Checked"), QLatin1String("AlbumComboBox-PartiallyChecked") })
        {
            if (m_savedQualityLists.contains(key))
            {
                group.writeEntry(key, m_savedQualityLists.value(key));
            }
            else
            {
                group.deleteEntry(key);
            }
        }

        m_qualitySelectionPrepared = false;
    }

    if (m_checkStateParent)
    {
        QString error;
        const bool removed = AlbumManager::instance()->deleteTAlbum(m_checkStateParent, error);
        m_checkStateParent     = nullptr;
        m_checkStateGrandchild = nullptr;
        QVERIFY2(removed, qPrintable(error));
    }

    m_selectedPhysicalAlbum = nullptr;
    m_albumChild            = nullptr;
}

void TestAlbumManager::testRemoveFromCurrentAlbums()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("CurrentA"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("CurrentB"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());

    QList<Album*> albums;
    albums << tagA << tagB;
    manager->setCurrentAlbums(albums);
    QCOMPARE(manager->currentAlbums().size(), 2);

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    manager->removeFromCurrentAlbums(tagB);
    QCOMPARE(manager->currentAlbums().size(), 1);
    QVERIFY(manager->currentAlbums().contains(tagA));
    QVERIFY(!manager->currentAlbums().contains(tagB));
    QCOMPARE(currentSpy.count(), 1);

    manager->removeFromCurrentAlbums(tagB);
    QCOMPARE(manager->currentAlbums().size(), 1);
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testSetCurrentAlbumsEmptyList()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tag = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("CurrentEmpty"), QString(), errMsg);
    QVERIFY2(tag, errMsg.toLatin1().constData());

    manager->setCurrentAlbums(QList<Album*>() << tag);
    QVERIFY(manager->currentAlbums().contains(tag));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    manager->setCurrentAlbums(QList<Album*>());
    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testRestoreLateTag()
{
    verifyRestoreLateTag(Qt::Checked, false);
}

void TestAlbumManager::testRestoreLateTagNotifies()
{
    verifyRestoreLateTag(Qt::Checked, true);
}

void TestAlbumManager::testRestoreLatePartialTag()
{
    verifyRestoreLateTag(Qt::PartiallyChecked, false);
}

void TestAlbumManager::testRestoreLatePartialTagNotifies()
{
    verifyRestoreLateTag(Qt::PartiallyChecked, true);
}

void TestAlbumManager::verifyRestoreLateTag(Qt::CheckState expectedState, bool checkNotification)
{
    AlbumManager* const manager = AlbumManager::instance();
    QString error;
    TAlbum* const parent = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("LateTagParent"),
                                                  QString(), error);
    QVERIFY2(parent, qPrintable(error));
    const auto removeParent = qScopeGuard([&]()
    {
        QString cleanupError;
        manager->deleteTAlbum(parent, cleanupError);
    });

    const int tagId = CoreDbAccess().db()->addTag(parent->id(), QLatin1String("LateTag"), QString(), 0);
    QVERIFY2(tagId > 0, "Could not add the late tag to the database");
    QVERIFY2(!manager->findTAlbum(tagId), "The late tag was already in the model");

    KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"));
    const QString key = QLatin1String("TagComboBox-Checked");
    const QString partialKey = QLatin1String("TagComboBox-PartiallyChecked");
    const bool hadKey = group.hasKey(key);
    const bool hadPartialKey = group.hasKey(partialKey);
    const QStringList saved = group.readEntry(key, QStringList());
    const QStringList savedPartial = group.readEntry(partialKey, QStringList());
    const auto restoreConfig = qScopeGuard([&]()
    {
        if (hadKey)
        {
            group.writeEntry(key, saved);
        }
        else
        {
            group.deleteEntry(key);
        }

        if (hadPartialKey)
        {
            group.writeEntry(partialKey, savedPartial);
        }
        else
        {
            group.deleteEntry(partialKey);
        }
    });
    group.writeEntry(key, (expectedState == Qt::Checked) ? QStringList() << QString::number(tagId)
                                                         : QStringList());
    group.writeEntry(partialKey, (expectedState == Qt::PartiallyChecked) ? QStringList() << QString::number(tagId)
                                                                          : QStringList());

    ImageQualityWidget widget(ImageQualityWidget::Normal);
    TagModel* const model = widget.findChild<TagModel*>();
    QVERIFY2(model, "Could not find the tag model");
    bool notified = false;
    QObject observer;
    connect(model, &TagModel::checkStateChanged, &observer,
            [&](Album* album, Qt::CheckState state)
            {
                if ((album->id() == tagId) && (state == expectedState))
                {
                    notified = true;
                }
            });
    widget.loadState();
    QMetaObject::invokeMethod(manager, "scanTAlbums");
    TAlbum* const tag = manager->findTAlbum(tagId);
    QVERIFY2(tag, "The late tag did not arrive in the model");

    if (checkNotification)
    {
        QVERIFY(notified);
    }
    else
    {
        QCOMPARE(model->checkState(tag), expectedState);
    }
}

void TestAlbumManager::testRemoveLateTag()
{
    verifyRemoveLateTag(false);
}

void TestAlbumManager::testRemoveLateTagCleansPendingState()
{
    verifyRemoveLateTag(true);
}

void TestAlbumManager::verifyRemoveLateTag(bool checkReuse)
{
    AlbumManager* const manager = AlbumManager::instance();

    QString error;

    // Prime the lazily created system tags with a throwaway tag, so that no tag
    // is created behind our back while the test runs: the removed tag has to stay
    // the highest id for SQLite to reuse it for the next created tag

    TAlbum* const primer = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("LateRemovePrimer"),
                                                  QString(), error);
    QVERIFY2(primer, qPrintable(error));

    ImageQualityWidget widget(ImageQualityWidget::Normal);
    TagModel* const model = widget.findChild<TagModel*>();
    QVERIFY2(model, "Could not find the tag model");

    QTreeView* tagView            = nullptr;
    AlbumFilterModel* tagFilter   = nullptr;
    const QList<QTreeView*> views = widget.findChildren<QTreeView*>();

    for (QTreeView* const candidate : views)
    {
        AlbumFilterModel* const filter = qobject_cast<AlbumFilterModel*>(candidate->model());

        if (filter && (filter->sourceAlbumModel() == model))
        {
            tagView   = candidate;
            tagFilter = filter;
            break;
        }
    }

    QVERIFY2(tagView, "Could not find the tag tree view");

    widget.loadState();
    QVERIFY2(manager->deleteTAlbum(primer, error), qPrintable(error));
    QMetaObject::invokeMethod(manager, "scanTAlbums");

    TAlbum* const tag = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("LateRemoveTag"),
                                              QString(), error);
    QVERIFY2(tag, qPrintable(error));

    const int tagId = tag->id();

    const auto removeTag = qScopeGuard([&]()
    {
        TAlbum* const stale = manager->findTAlbum(tagId);

        if (stale)
        {
            QString cleanupError;
            manager->deleteTAlbum(stale, cleanupError);
        }
    });

    // Pending saved view state for the tag: it is selected when the view state loads

    KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"));
    const QString key = QLatin1String("TagComboBox-Selection");
    const bool hadKey = group.hasKey(key);
    const QStringList saved = group.readEntry(key, QStringList());
    const auto restoreConfig = qScopeGuard([&]()
    {
        if (hadKey)
        {
            group.writeEntry(key, saved);
        }
        else
        {
            group.deleteEntry(key);
        }
    });
    group.writeEntry(key, QStringList() << QString::number(tagId));

    widget.loadState();

    QVERIFY2(tagFilter->indexForAlbum(tag).isValid(),
             "The tag is not visible in the tag tree view");

    // The pending saved state selected the tag during the initial restore

    QVERIFY(tagView->selectionModel()->isSelected(tagFilter->indexForAlbum(tag)));

    // Remove the tag while saved state is still pending: the removal reaches the
    // view through rowsAboutToBeRemoved, which must clean up the pending state

    QVERIFY2(manager->deleteTAlbum(tag, error), qPrintable(error));

    QVERIFY(!manager->findTAlbum(tagId));

    bool stillVisible = false;

    for (int i = 0 ; i < tagView->model()->rowCount() ; ++i)
    {
        Album* const a = tagFilter->albumForIndex(tagView->model()->index(i, 0));

        if (a && (a->id() == tagId))
        {
            stillVisible = true;
        }
    }

    QVERIFY(!stillVisible);

    if (checkReuse)
    {
        // The removed tag held the highest id and nothing creates tags in between,
        // so SQLite reuses its id for the next tag; the pending state must have
        // been cleaned up with the removal, so the new tag must not inherit the
        // saved selection

        TAlbum* const newTag = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("LateRemoveReused"),
                                                      QString(), error);
        QVERIFY2(newTag, qPrintable(error));
        QCOMPARE(newTag->id(), tagId);

        const QModelIndex newIndex = tagFilter->indexForAlbum(newTag);
        QVERIFY2(newIndex.isValid(), "The new tag is not visible in the tag tree view");
        QVERIFY(!tagView->selectionModel()->isSelected(newIndex));
    }
}

void TestAlbumManager::testRecursiveTagCheckReachesGrandchild()
{
    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    model.setCheckable(true);
    model.setRecursive(true);

    model.setCheckState(m_checkStateParent, Qt::Checked);

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::Checked);
}

void TestAlbumManager::testNonRecursiveTagCheckLeavesGrandchildUnchecked()
{
    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    model.setCheckable(true);
    model.setRecursive(false);

    model.setCheckState(m_checkStateParent, Qt::Checked);

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::Unchecked);
}

void TestAlbumManager::prepareImageQualitySelection(Album* album)
{
    KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"));
    m_savedQualityBooleans.clear();
    m_savedQualityLists.clear();

    for (const QString key : { QLatin1String("UseWholeAlbumsEntry"), QLatin1String("UseWholeTagsEntry") })
    {
        if (group.hasKey(key))
        {
            m_savedQualityBooleans.insert(key, group.readEntry(key, false));
        }
    }

    for (const QString key : { QLatin1String("TagComboBox-Checked"), QLatin1String("TagComboBox-PartiallyChecked"),
                               QLatin1String("AlbumComboBox-Checked"), QLatin1String("AlbumComboBox-PartiallyChecked") })
    {
        if (group.hasKey(key))
        {
            m_savedQualityLists.insert(key, group.readEntry(key, QStringList()));
        }
    }

    m_qualitySelectionPrepared = true;
    group.writeEntry("UseWholeAlbumsEntry", false);
    group.writeEntry("UseWholeTagsEntry", false);
    group.writeEntry("TagComboBox-Checked", album->type() == Album::TAG ? QStringList() << QString::number(album->id())
                                                                        : QStringList());
    group.writeEntry("TagComboBox-PartiallyChecked", QStringList());
    group.writeEntry("AlbumComboBox-Checked", album->type() == Album::PHYSICAL ? QStringList() << QString::number(album->id())
                                                                               : QStringList());
    group.writeEntry("AlbumComboBox-PartiallyChecked", QStringList());
}

void TestAlbumManager::testImageQualityRestoresSelectedTag()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QVERIFY(widget.settings().albums.contains(m_checkStateGrandchild));
}

void TestAlbumManager::testImageQualityRestoresExactTagSelection()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    const QList<Album*> albums = widget.settings().albums;
    QCOMPARE(QSet<Album*>(albums.cbegin(), albums.cend()), QSet<Album*>{ m_checkStateGrandchild });
}

void TestAlbumManager::testImageQualityRestoresTagSummary()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QString summary;

    for (const QComboBox* const combo : widget.findChildren<QComboBox*>())
    {
        if (combo->inherits("Digikam::TagTreeViewSelectComboBox"))
        {
            summary = combo->currentText();
        }
    }

    QCOMPARE(summary, m_checkStateGrandchild->title());
}

void TestAlbumManager::testImageQualityRestoresDescendantOfSelectedTag()
{
    prepareImageQualitySelection(m_checkStateParent);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QVERIFY(widget.settings().albums.contains(m_checkStateGrandchild));
}

void TestAlbumManager::testImageQualityRestoresPartiallyCheckedDescendant()
{
    prepareImageQualitySelection(m_checkStateParent);
    KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"))
                               .writeEntry("TagComboBox-PartiallyChecked",
                                           QStringList() << QString::number(m_checkStateGrandchild->id()));
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    TagModel* const model = widget.findChild<TagModel*>();
    QVERIFY2(model, "Could not find the tag model");
    widget.loadState();

    QCOMPARE(model->checkState(m_checkStateGrandchild), Qt::PartiallyChecked);
}

void TestAlbumManager::testImageQualityRestoresSelectedAlbum()
{
    setupSelectedPhysicalAlbum();
    prepareImageQualitySelection(m_selectedPhysicalAlbum);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QVERIFY(widget.settings().albums.contains(m_selectedPhysicalAlbum));
}

void TestAlbumManager::testImageQualityRestoresAlbumSummary()
{
    setupSelectedPhysicalAlbum();
    prepareImageQualitySelection(m_selectedPhysicalAlbum);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QString summary;

    for (const QComboBox* const combo : widget.findChildren<QComboBox*>())
    {
        if (combo->inherits("Digikam::AlbumTreeViewSelectComboBox"))
        {
            summary = combo->currentText();
        }
    }

    // the hard-coded count intentionally pins the current summary text

    QCOMPARE(summary, i18np("1 Album selected", "%1 Albums selected", 3));
}

void TestAlbumManager::testImageQualityRestoresAllAlbumsMode()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"))
                               .writeEntry("UseWholeAlbumsEntry", true);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QVERIFY(widget.settings().wholeAlbums);
}

void TestAlbumManager::testImageQualityRestoresPartiallyCheckedAlbum()
{
    setupSelectedPhysicalAlbum();
    prepareImageQualitySelection(m_selectedPhysicalAlbum);
    KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"))
                               .writeEntry("AlbumComboBox-PartiallyChecked",
                                           QStringList() << QString::number(m_albumChild->id()));
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    AlbumModel* const model = widget.findChild<AlbumModel*>();
    QVERIFY2(model, "Could not find the album model");
    widget.loadState();

    QCOMPARE(model->checkState(m_albumChild), Qt::PartiallyChecked);
}

void TestAlbumManager::testImageQualityRestoresAllTagsMode()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"))
                               .writeEntry("UseWholeTagsEntry", true);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QVERIFY(widget.settings().albums.contains(m_checkStateParent));
}

void TestAlbumManager::testImageQualityRestoreNotifiesCheckedTag()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    TagModel* const model = widget.findChild<TagModel*>();
    QVERIFY2(model, "Could not find the tag model");

    bool notifiedChecked = false;
    QObject observer;
    connect(model, &TagModel::checkStateChanged, &observer,
            [&](Album* album, Qt::CheckState state)
            {
                if ((album->id() == m_checkStateGrandchild->id()) && (state == Qt::Checked))
                {
                    notifiedChecked = true;
                }
            });

    widget.loadState();

    QVERIFY(notifiedChecked);
}

void TestAlbumManager::testImageQualityRestoreNotificationCount()
{
    prepareImageQualitySelection(m_checkStateParent);
    KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"))
                               .writeEntry("TagComboBox-Checked",
                                           QStringList() << QString::number(m_checkStateParent->id())
                                                         << QString::number(m_checkStateGrandchild->id()));
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    TagModel* const model = widget.findChild<TagModel*>();
    QVERIFY2(model, "Could not find the tag model");

    int notifications = 0;
    QObject observer;
    connect(model, &TagModel::checkStateChanged, &observer,
            [&](Album*, Qt::CheckState)
            {
                ++notifications;
            });

    widget.loadState();

    // one signal per restored node

    QCOMPARE(notifications, 3);
}

void TestAlbumManager::testImageQualityRestoreShowsTagClearButton()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);

    QWidget* tagClearButton = nullptr;

    for (QWidget* const child : widget.findChildren<QWidget*>())
    {
        if (child->toolTip() == i18nc("@info:tooltip", "Reset selected tags"))
        {
            tagClearButton = child;
        }
    }

    QVERIFY2(tagClearButton, "Could not find the tag clear button");

    VisibilityRecorder recorder;
    connect(tagClearButton, SIGNAL(visibleChanged(bool)), &recorder, SLOT(record(bool)));
    widget.loadState();

    QVERIFY(recorder.shown);
}

void TestAlbumManager::testImageQualityRestoreUpdatesTagsTabText()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    QTabWidget* const tabs = widget.findChild<QTabWidget*>();
    QVERIFY2(tabs, "Could not find the tab widget");
    widget.loadState();

    // the hard-coded tab index and count intentionally pin the current tab text

    QCOMPARE(tabs->tabBar()->tabText(1), i18nc("@title", "Tags (%1)", 1));
}

void TestAlbumManager::testImageQualityRestoreEmitsSelectionChanged()
{
    prepareImageQualitySelection(m_checkStateGrandchild);
    ImageQualityWidget widget(ImageQualityWidget::Normal);

    QObject* selectors = nullptr;

    for (QObject* const child : widget.findChildren<QObject*>(QLatin1String("Image Quality Settings")))
    {
        if (QLatin1String(child->metaObject()->className()) == QLatin1String("Digikam::AlbumSelectors"))
        {
            selectors = child;
        }
    }

    QVERIFY2(selectors, "Could not find the album selectors");

    EmissionRecorder recorder;
    connect(selectors, SIGNAL(signalSelectionChanged()), &recorder, SLOT(record()));
    widget.loadState();

    QVERIFY(recorder.emitted);
}

void TestAlbumManager::testImageQualityRestoresPartialSummary()
{
    prepareImageQualitySelection(m_checkStateParent);
    KSharedConfig::openConfig()->group(QLatin1String("Image Quality Settings"))
                               .writeEntry("TagComboBox-PartiallyChecked",
                                           QStringList() << QString::number(m_checkStateGrandchild->id()));
    ImageQualityWidget widget(ImageQualityWidget::Normal);
    widget.loadState();

    QString summary;

    for (const QComboBox* const combo : widget.findChildren<QComboBox*>())
    {
        if (combo->inherits("Digikam::TagTreeViewSelectComboBox"))
        {
            summary = combo->currentText();
        }
    }

    // the hard-coded counts intentionally pin the current summary text

    QCOMPARE(summary, i18np("1 Tag selected", "%1 Tags selected", 2) + QLatin1String(", ") +
                      i18np("1 Tag excluded", "%1 Tags excluded", 1));
}

void TestAlbumManager::testDeleteCurrentTAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tag = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("CurrentTag"), QString(), errMsg);
    QVERIFY2(tag, errMsg.toLatin1().constData());

    manager->setCurrentAlbums(QList<Album*>() << tag);
    QVERIFY(manager->currentAlbums().contains(tag));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    QVERIFY2(manager->deleteTAlbum(tag, errMsg), errMsg.toLatin1().constData());

    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testDeleteCurrentSAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    SAlbum* const search        = manager->createSAlbum(QLatin1String("CurrentSearch"),
                                                        DatabaseSearch::AdvancedSearch,
                                                        minimalSearchQuery());
    QVERIFY(search != nullptr);

    manager->setCurrentAlbums(QList<Album*>() << search);
    QVERIFY(manager->currentAlbums().contains(search));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    QVERIFY(manager->deleteSAlbum(search));

    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testScanRebuildClearsCurrentSAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    SAlbum* const search        = manager->createSAlbum(QLatin1String("VanishingSearch"),
                                                        DatabaseSearch::AdvancedSearch,
                                                        minimalSearchQuery());
    QVERIFY(search != nullptr);

    manager->setCurrentAlbums(QList<Album*>() << search);
    QVERIFY(manager->currentAlbums().contains(search));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    // Remove the search behind the manager's back, as an external database change does.

    CoreDbAccess().db()->deleteSearch(search->id());

    // The deferred scan rebuild must drop the stale SAlbum from current albums.

    QMetaObject::invokeMethod(manager, "scanSAlbums");

    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testScanRemovesDeletedTAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tag    = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("VanishingTag"), QString(), errMsg);
    QVERIFY2(tag, errMsg.toLatin1().constData());
    TAlbum* const keeper = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("SurvivingTag"), QString(), errMsg);
    QVERIFY2(keeper, errMsg.toLatin1().constData());

    const int newTagId   = CoreDbAccess().db()->addTag(0, QLatin1String("AddedTag"), QString(), 0);
    QVERIFY2(newTagId != -1, "Failed to add tag to database");
    const int tagId      = tag->id();

    manager->setCurrentAlbums(QList<Album*>() << tag << keeper);
    QVERIFY(manager->currentAlbums().contains(tag));
    QVERIFY(manager->currentAlbums().contains(keeper));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);
    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    // Remove the tag behind the manager's back, as another process does.

    CoreDbAccess().db()->deleteTag(tagId);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    QVERIFY(manager->findTAlbum(tagId) == nullptr);
    QVERIFY(manager->allTAlbums().contains(keeper));
    QVERIFY(manager->findTAlbum(newTagId) != nullptr);

    QCOMPARE(manager->currentAlbums().size(), 1);
    QVERIFY(manager->currentAlbums().contains(keeper));
    QCOMPARE(currentSpy.count(), 1);
    QCOMPARE(deletedSpy.count(), 1);
}

void TestAlbumManager::testScanRemovesDeletedTAlbumTree()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const parent        = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("VanishingParent"), QString(), errMsg);
    QVERIFY2(parent, errMsg.toLatin1().constData());
    TAlbum* const child         = manager->createTAlbum(parent, QLatin1String("VanishingChild"), QString(), errMsg);
    QVERIFY2(child, errMsg.toLatin1().constData());

    const int parentId          = parent->id();
    const int childId           = child->id();

    manager->setCurrentAlbums(QList<Album*>() << child);
    QVERIFY(manager->currentAlbums().contains(child));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);
    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    // Remove the whole tag subtree behind the manager's back. The SQLite
    // delete_tagstree trigger cascade-deletes the descendant rows with the parent.

    CoreDbAccess().db()->deleteTag(parentId);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    QVERIFY(manager->findTAlbum(parentId) == nullptr);
    QVERIFY(manager->findTAlbum(childId) == nullptr);
    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);

    // Each album is removed exactly once, the child with its parent.

    QCOMPARE(deletedSpy.count(), 2);
}

void TestAlbumManager::testScanRemovesNestedStaleTAlbums()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const grandparent   = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("VanishingGrandparent"), QString(), errMsg);
    QVERIFY2(grandparent, errMsg.toLatin1().constData());
    TAlbum* const middle        = manager->createTAlbum(grandparent, QLatin1String("VanishingMiddleTag"), QString(), errMsg);
    QVERIFY2(middle, errMsg.toLatin1().constData());
    TAlbum* const grandchild    = manager->createTAlbum(middle, QLatin1String("VanishingGrandchild"), QString(), errMsg);
    QVERIFY2(grandchild, errMsg.toLatin1().constData());

    const int grandparentId     = grandparent->id();
    const int middleId          = middle->id();
    const int grandchildId      = grandchild->id();

    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    // Remove the nested subtree behind the manager's back. The SQLite
    // delete_tagstree trigger cascade-deletes every descendant row, so one
    // deleteTag removes all three rows; a row outliving its parent is only
    // reachable on MariaDB, whose trigger prunes TagsTree alone.

    CoreDbAccess().db()->deleteTag(grandparentId);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    QVERIFY(manager->findTAlbum(grandparentId) == nullptr);
    QVERIFY(manager->findTAlbum(middleId) == nullptr);
    QVERIFY(manager->findTAlbum(grandchildId) == nullptr);
    QCOMPARE(deletedSpy.count(), 3);
}

void TestAlbumManager::testScanRecreatesMovedTAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const oldParent     = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("VanishingMoveParent"), QString(), errMsg);
    QVERIFY2(oldParent, errMsg.toLatin1().constData());
    TAlbum* const newParent     = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("SurvivingMoveParent"), QString(), errMsg);
    QVERIFY2(newParent, errMsg.toLatin1().constData());
    TAlbum* const movedTag      = manager->createTAlbum(oldParent, QLatin1String("MovedTag"), QString(), errMsg);
    QVERIFY2(movedTag, errMsg.toLatin1().constData());

    const int oldParentId       = oldParent->id();
    const int newParentId       = newParent->id();
    const int movedTagId        = movedTag->id();

    manager->setCurrentAlbums(QList<Album*>() << movedTag);
    QVERIFY(manager->currentAlbums().contains(movedTag));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    // Record only this test's tags: a scan can also emit for tags created
    // behind the manager's back (e.g. the count job's person tags).

    QStringList lifecycleOrder;
    QObject lifecycleScope;

    QObject::connect(manager, &AlbumManager::signalAlbumDeleted, &lifecycleScope,
                     [&lifecycleOrder, movedTagId, oldParentId](Album* a)
        {
            if ((a->id() == movedTagId) || (a->id() == oldParentId))
            {
                lifecycleOrder << QLatin1String("deleted:") + QString::number(a->id());
            }
        });

    QObject::connect(manager, &AlbumManager::signalAlbumAdded, &lifecycleScope,
                     [&lifecycleOrder, movedTagId](Album* a)
        {
            if (a->id() == movedTagId)
            {
                lifecycleOrder << QLatin1String("added:") + QString::number(a->id());
            }
        });

    // Move the tag behind the manager's back, then remove its old parent.

    CoreDbAccess().db()->setTagParentID(movedTagId, newParentId);
    CoreDbAccess().db()->deleteTag(oldParentId);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    QVERIFY(manager->findTAlbum(oldParentId) == nullptr);

    TAlbum* const recreated = manager->findTAlbum(movedTagId);
    QVERIFY2(recreated, "Moved tag album was not recreated under its new parent");
    QVERIFY(recreated->parent() == newParent);

    // Front-ends observe a deleted+added pair for the moved tag, the deletion first.

    QCOMPARE(lifecycleOrder,
             QStringList() << QLatin1String("deleted:") + QString::number(movedTagId)
                           << QLatin1String("deleted:") + QString::number(oldParentId)
                           << QLatin1String("added:")   + QString::number(movedTagId));

    // The freed album leaves the current selection; recreation does not restore it.

    QVERIFY(manager->currentAlbums().isEmpty());
    QVERIFY(!manager->currentAlbums().contains(recreated));
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testScanKeepsInternalTAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    // Create the internal color-label tag the way the label machinery does,
    // which also creates its internal root parent.

    const int redTagId          = TagsCache::instance()->getOrCreateInternalTag(InternalTagName::colorLabelRed());
    QVERIFY2(redTagId > 0, "Failed to create the internal color-label tag");

    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    // scanTags() returns internal tags as well, so the scan creates their albums.

    TAlbum* const internalRoot  = manager->findTAlbum(QLatin1String("/_Digikam_Internal_Tags_"));
    QVERIFY2(internalRoot, "Internal root tag has no album after scan");

    TAlbum* const redTag        = manager->findTAlbum(redTagId);
    QVERIFY2(redTag, "Internal color-label tag has no album after scan");
    QVERIFY(redTag->parent() == internalRoot);
    QVERIFY(redTag->isInternalTag());
    QVERIFY(internalRoot->isInternalTag());

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    // An internal tag is never absent from the scan: the same albums must survive.

    QVERIFY(manager->findTAlbum(redTagId) == redTag);
    QVERIFY(manager->findTAlbum(QLatin1String("/_Digikam_Internal_Tags_")) == internalRoot);
    QCOMPARE(deletedSpy.count(), 0);
}

void TestAlbumManager::testScanKeepsTAlbumsOnFailedScanQuery()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const parent        = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("ScanFailureParent"), QString(), errMsg);
    QVERIFY2(parent, errMsg.toLatin1().constData());
    TAlbum* const child         = manager->createTAlbum(parent, QLatin1String("ScanFailureChild"), QString(), errMsg);
    QVERIFY2(child, errMsg.toLatin1().constData());

    const int parentId          = parent->id();
    const int childId           = child->id();

    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    // Hide the Tags table so the scan query fails, as a transient database failure does.

    QVERIFY2(hideDbTable(QLatin1String("Tags")), "Failed to hide the Tags table");

    BdEngineBackend::QueryState scanState;
    CoreDbAccess().db()->scanTags(&scanState);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    // Capture the tree before restoring, so a failing assertion cannot leave the table hidden.

    const bool parentSurvived   = (manager->findTAlbum(parentId) != nullptr);
    const bool childSurvived    = (manager->findTAlbum(childId) != nullptr);
    const int  deletionCount    = deletedSpy.count();

    QVERIFY2(restoreDbTable(QLatin1String("Tags")), "Failed to restore the Tags table");

    QVERIFY2(scanState != BdEngineBackend::NoErrors, "scanTags did not report the failed query");
    QVERIFY2(parentSurvived, "Failed scan wiped the tag tree");
    QVERIFY2(childSurvived, "Failed scan wiped the tag tree");
    QCOMPARE(deletionCount, 0);

    // The next scan reconciles against the working database again.

    CoreDbAccess().db()->scanTags(&scanState);
    QVERIFY2(scanState == BdEngineBackend::NoErrors, "scanTags still reports an error after recovery");

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    QVERIFY(manager->findTAlbum(parentId) != nullptr);
    QVERIFY(manager->findTAlbum(childId) != nullptr);
    QCOMPARE(deletedSpy.count(), 0);
}

void TestAlbumManager::testScanKeepsSAlbumsOnFailedScanQuery()
{
    AlbumManager* const manager = AlbumManager::instance();

    const SAlbum* const search  = manager->createSAlbum(QLatin1String("ScanFailureSearch"),
                                                        DatabaseSearch::AdvancedSearch,
                                                        minimalSearchQuery());
    QVERIFY(search != nullptr);

    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    // Hide the Searches table so the scan query fails, as a transient database failure does.

    QVERIFY2(hideDbTable(QLatin1String("Searches")), "Failed to hide the Searches table");

    BdEngineBackend::QueryState scanState;
    CoreDbAccess().db()->scanSearches(&scanState);

    QMetaObject::invokeMethod(manager, "scanSAlbums");

    // Capture the tree before restoring, so a failing assertion cannot leave the table hidden.

    const bool searchSurvived   = (manager->findSAlbum(QLatin1String("ScanFailureSearch")) != nullptr);
    const int  deletionCount    = deletedSpy.count();

    QVERIFY2(restoreDbTable(QLatin1String("Searches")), "Failed to restore the Searches table");

    QVERIFY2(scanState != BdEngineBackend::NoErrors, "scanSearches did not report the failed query");
    QVERIFY2(searchSurvived, "Failed scan wiped the search tree");
    QCOMPARE(deletionCount, 0);

    // The next scan reconciles against the working database again.

    CoreDbAccess().db()->scanSearches(&scanState);
    QVERIFY2(scanState == BdEngineBackend::NoErrors, "scanSearches still reports an error after recovery");

    QMetaObject::invokeMethod(manager, "scanSAlbums");

    QVERIFY(manager->findSAlbum(QLatin1String("ScanFailureSearch")) != nullptr);
    QCOMPARE(deletedSpy.count(), 0);
}

void TestAlbumManager::testScanKeepsPAlbumsOnFailedScanQuery()
{
    AlbumManager* const manager = AlbumManager::instance();

    PAlbum* rootAlbum           = nullptr;

    const AlbumList palbums     = manager->allPAlbums();

    for (Album* const album : std::as_const(palbums))
    {
        PAlbum* const palbum = static_cast<PAlbum*>(album);

        if (palbum->isAlbumRoot() && !palbum->isRoot())
        {
            rootAlbum = palbum;
            break;
        }
    }

    QVERIFY2(rootAlbum, "No album root found for the collection");

    QSignalSpy deletedSpy(manager, &AlbumManager::signalAlbumDeleted);

    // Hide the Albums table so the scan query fails, as a transient database failure does.

    QVERIFY2(hideDbTable(QLatin1String("Albums")), "Failed to hide the Albums table");

    BdEngineBackend::QueryState scanState;
    CoreDbAccess().db()->scanAlbums(&scanState);

    QMetaObject::invokeMethod(manager, "scanPAlbums");

    // Capture the tree before restoring, so a failing assertion cannot leave the table hidden.

    const bool rootSurvived     = manager->allPAlbums().contains(rootAlbum);
    const int  deletionCount    = deletedSpy.count();

    QVERIFY2(restoreDbTable(QLatin1String("Albums")), "Failed to restore the Albums table");

    QVERIFY2(scanState != BdEngineBackend::NoErrors, "scanAlbums did not report the failed query");
    QVERIFY2(rootSurvived, "Failed scan wiped the album tree");
    QCOMPARE(deletionCount, 0);

    // The next scan reconciles against the working database again.

    CoreDbAccess().db()->scanAlbums(&scanState);
    QVERIFY2(scanState == BdEngineBackend::NoErrors, "scanAlbums still reports an error after recovery");

    QMetaObject::invokeMethod(manager, "scanPAlbums");

    QVERIFY(manager->allPAlbums().contains(rootAlbum));
    QCOMPARE(deletedSpy.count(), 0);
}

void TestAlbumManager::testDeleteCurrentPAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    PAlbum* parent              = nullptr;

    const AlbumList palbums     = manager->allPAlbums();

    for (Album* const album : std::as_const(palbums))
    {
        PAlbum* const palbum = static_cast<PAlbum*>(album);

        if (palbum->isAlbumRoot() && !palbum->isRoot())
        {
            parent = palbum;
            break;
        }
    }

    QVERIFY2(parent, "No album root found for the collection");

    const QString albumName     = QLatin1String("CurrentPAlbum-")
                                  + QTime::currentTime().toString(QLatin1String("hhmmsszzz"));
    m_palbumFolderPath          = QDir(parent->folderPath()).filePath(albumName);

    QString errMsg;
    PAlbum* const album         = manager->createPAlbum(parent, albumName,
                                                        QString(), QDate(2020, 1, 1),
                                                        QLatin1String("Test"), errMsg);
    QVERIFY2(album, errMsg.toLatin1().constData());

    manager->setCurrentAlbums(QList<Album*>() << album);
    QVERIFY(manager->currentAlbums().contains(album));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    CoreDbAccess().db()->deleteAlbum(album->id());

    QMetaObject::invokeMethod(manager, "scanPAlbums");

    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testDeleteCurrentDAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    QMap<QDateTime, int> datesMap;
    datesMap[QDateTime(QDate(2020, 6, 15), QTime(12, 0))] = 3;

    connect(this, SIGNAL(datesJobData(QMap<QDateTime,int>)),
            manager, SLOT(slotDatesJobData(QMap<QDateTime,int>)));

    Q_EMIT datesJobData(datesMap);

    DAlbum* currentAlbum        = nullptr;

    const AlbumList dalbums = manager->allDAlbums();

    for (Album* const album : std::as_const(dalbums))
    {
        DAlbum* const dalbum = static_cast<DAlbum*>(album);

        if ((dalbum->range() == DAlbum::Month) && (dalbum->date() == QDate(2020, 6, 1)))
        {
            currentAlbum = dalbum;
            break;
        }
    }

    QVERIFY2(currentAlbum, "Month DAlbum was not created");

    manager->setCurrentAlbums(QList<Album*>() << currentAlbum);
    QVERIFY(manager->currentAlbums().contains(currentAlbum));

    QSignalSpy currentSpy(manager, &AlbumManager::signalAlbumCurrentChanged);

    QMap<QDateTime, int> otherDatesMap;
    otherDatesMap[QDateTime(QDate(2019, 3, 2), QTime(12, 0))] = 1;

    Q_EMIT datesJobData(otherDatesMap);

    QVERIFY(manager->currentAlbums().isEmpty());
    QCOMPARE(currentSpy.count(), 1);
}

void TestAlbumManager::testAlbumHistoryPurgeFromBackward()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryA"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryB"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryC"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    history.addAlbums(QList<Album*>() << tagA, &widget);
    history.addAlbums(QList<Album*>() << tagA << tagB, &widget);
    history.addAlbums(QList<Album*>() << tagB, &widget);
    history.addAlbums(QList<Album*>() << tagC, &widget);

    history.deleteAlbum(tagA);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagC);

    QStringList backwardTitles;
    history.getBackwardHistory(backwardTitles);
    QCOMPARE(backwardTitles, QStringList() << QLatin1String("HistoryB"));
}

void TestAlbumManager::testAlbumHistoryPurgeFromForward()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryD"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryE"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryF"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    history.addAlbums(QList<Album*>() << tagC, &widget);
    history.addAlbums(QList<Album*>() << tagA, &widget);
    history.addAlbums(QList<Album*>() << tagA << tagB, &widget);

    QList<Album*> walkedAlbums;
    QWidget* walkedWidget       = nullptr;
    history.back(walkedAlbums, &walkedWidget, 2);

    history.deleteAlbum(tagA);

    QVERIFY(history.isForwardEmpty());

    QStringList forwardTitles;
    history.getForwardHistory(forwardTitles);
    QVERIFY(forwardTitles.isEmpty());
}

void TestAlbumManager::testAlbumHistoryPurgeOnRealDeletion()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryG"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryH"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryI"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    connect(manager, SIGNAL(signalAlbumDeleted(Album*)),
            &history, SLOT(slotAlbumDeleted(Album*)));

    history.addAlbums(QList<Album*>() << tagA, &widget);
    history.addAlbums(QList<Album*>() << tagA << tagB, &widget);
    history.addAlbums(QList<Album*>() << tagB, &widget);
    history.addAlbums(QList<Album*>() << tagC, &widget);

    QVERIFY2(manager->deleteTAlbum(tagA, errMsg), errMsg.toLatin1().constData());

    QStringList backwardTitles;
    history.getBackwardHistory(backwardTitles);
    QCOMPARE(backwardTitles, QStringList() << QLatin1String("HistoryH"));

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagC);

    QList<Album*> walkedAlbums;
    QWidget* walkedWidget       = nullptr;
    history.back(walkedAlbums, &walkedWidget);
    QVERIFY(walkedAlbums.first() == tagB);
}

void TestAlbumManager::testAlbumHistoryPurgeOnScanRemoval()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryQ"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryR"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryS"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    connectHistorySlots(&history);

    history.addAlbums(QList<Album*>() << tagA, &widget);
    history.addAlbums(QList<Album*>() << tagA << tagB, &widget);
    history.addAlbums(QList<Album*>() << tagB, &widget);
    history.addAlbums(QList<Album*>() << tagC, &widget);

    const int tagAId = tagA->id();

    // Remove the tag behind the manager's back, as another process does.

    CoreDbAccess().db()->deleteTag(tagAId);

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    QVERIFY(manager->findTAlbum(tagAId) == nullptr);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagC);

    QStringList backwardTitles;
    history.getBackwardHistory(backwardTitles);
    QCOMPARE(backwardTitles, QStringList() << QLatin1String("HistoryR"));

    QList<Album*> walkedAlbums;
    QWidget* walkedWidget       = nullptr;
    history.back(walkedAlbums, &walkedWidget);
    QVERIFY(walkedAlbums.first() == tagB);
}

void TestAlbumManager::testAlbumHistoryPurgeCurrentEntry()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tag           = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryJ"), QString(), errMsg);
    QVERIFY2(tag, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    history.addAlbums(QList<Album*>() << tag, &widget);

    history.deleteAlbum(tag);

    QVERIFY(history.isBackwardEmpty());
    QVERIFY(history.isForwardEmpty());
}

void TestAlbumManager::testAlbumHistoryPurgeRefillsForward()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagK          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryK"), QString(), errMsg);
    QVERIFY2(tagK, errMsg.toLatin1().constData());
    TAlbum* const tagL          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryL"), QString(), errMsg);
    QVERIFY2(tagL, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    history.addAlbums(QList<Album*>() << tagK, &widget);
    history.addAlbums(QList<Album*>() << tagL, &widget);

    QList<Album*> walkedAlbums;
    QWidget* walkedWidget       = nullptr;
    history.back(walkedAlbums, &walkedWidget);

    history.deleteAlbum(tagK);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagL);

    QVERIFY(history.isForwardEmpty());
}

void TestAlbumManager::testAlbumHistoryDeletionBracketGuard()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tag           = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryM"), QString(), errMsg);
    QVERIFY2(tag, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    history.slotAlbumAboutToBeDeleted(tag);

    history.addAlbums(QList<Album*>() << tag, &widget);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == nullptr);

    QHash<LabelsTreeView::Labels, QList<int> > labels;
    history.addAlbums(QList<Album*>() << tag, &widget, labels);

    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == nullptr);

    history.slotAlbumHasBeenDeleted(tag);

    history.addAlbums(QList<Album*>() << tag, &widget);

    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tag);
}

void TestAlbumManager::testAlbumHistoryIgnoresDeletionDrivenChanges()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryN"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryO"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("HistoryP"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    connect(manager, SIGNAL(signalAlbumAboutToBeDeleted(Album*)),
            &history, SLOT(slotAlbumAboutToBeDeleted(Album*)));

    connect(manager, SIGNAL(signalAlbumDeleted(Album*)),
            &history, SLOT(slotAlbumDeleted(Album*)));

    connect(manager, SIGNAL(signalAlbumHasBeenDeleted(Album*)),
            &history, SLOT(slotAlbumHasBeenDeleted(Album*)));

    QMetaObject::Connection pushConnection =
        connect(manager, &AlbumManager::signalAlbumCurrentChanged, &history,
                [&history, &widget]()
            {
                history.addAlbums(AlbumManager::instance()->currentAlbums(), &widget);
            }
    );

    manager->setCurrentAlbums(QList<Album*>() << tagC);
    manager->setCurrentAlbums(QList<Album*>() << tagA);

    QList<Album*> walkedAlbums;
    QWidget* walkedWidget       = nullptr;
    history.back(walkedAlbums, &walkedWidget);

    QVERIFY(!history.isForwardEmpty());

    manager->setCurrentAlbums(QList<Album*>() << tagC);

    manager->setCurrentAlbums(QList<Album*>() << tagA << tagB);

    QVERIFY2(manager->deleteTAlbum(tagA, errMsg), errMsg.toLatin1().constData());

    QVERIFY(history.isBackwardEmpty());

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagC);

    QStringList forwardTitles;
    history.getForwardHistory(forwardTitles);
    QVERIFY(forwardTitles.isEmpty());

    disconnect(pushConnection);

    history.addAlbums(QList<Album*>() << tagB, &widget);

    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagB);
}

void TestAlbumManager::testAlbumHistoryKeepsEntriesOnTAlbumMove()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveKeepA"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveKeepB"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveKeepC"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    connectHistorySlots(&history);

    history.addAlbums(QList<Album*>() << tagC, &widget);
    history.addAlbums(QList<Album*>() << tagA << tagB, &widget);

    QVERIFY2(manager->moveTAlbum(tagB, tagC, errMsg), errMsg.toLatin1().constData());

    QVERIFY(tagB->parent() == tagC);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagA);

    QVERIFY(!history.isBackwardEmpty());

    QStringList backwardTitles;
    history.getBackwardHistory(backwardTitles);
    QCOMPARE(backwardTitles, QStringList() << QLatin1String("MoveKeepC"));

    QList<Album*> walkedAlbums;
    QWidget* walkedWidget       = nullptr;
    history.back(walkedAlbums, &walkedWidget);
    QVERIFY(walkedAlbums == QList<Album*>() << tagC);

    QVERIFY(!history.isForwardEmpty());

    QStringList forwardTitles;
    history.getForwardHistory(forwardTitles);
    QCOMPARE(forwardTitles, QStringList() << QLatin1String("MoveKeepA/MoveKeepB"));
}

void TestAlbumManager::testAlbumHistoryIgnoresMoveWindowChanges()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveSpanA"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveSpanB"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveSpanC"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    connectHistorySlots(&history);

    history.addAlbums(QList<Album*>() << tagC, &widget);
    history.addAlbums(QList<Album*>() << tagA << tagB, &widget);

    // signalAlbumAdded arrives between signalAlbumHasBeenDeleted and
    // signalAlbumMoved: a listener changing the selection there must not
    // push a history entry.

    QMetaObject::Connection pushConnection =
        connect(manager, &AlbumManager::signalAlbumAdded, &history,
                [&history, &widget, tagC]()
            {
                history.addAlbums(QList<Album*>() << tagC, &widget);
            }
    );

    QVERIFY2(manager->moveTAlbum(tagB, tagC, errMsg), errMsg.toLatin1().constData());

    disconnect(pushConnection);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagA);

    QStringList backwardTitles;
    history.getBackwardHistory(backwardTitles);
    QCOMPARE(backwardTitles, QStringList() << QLatin1String("MoveSpanC"));

    history.addAlbums(QList<Album*>() << tagB, &widget);

    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagB);
}

void TestAlbumManager::testAlbumHistoryPurgesTAlbumAfterMove()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagD          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MovePurgeD"), QString(), errMsg);
    QVERIFY2(tagD, errMsg.toLatin1().constData());
    TAlbum* const tagE          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MovePurgeE"), QString(), errMsg);
    QVERIFY2(tagE, errMsg.toLatin1().constData());
    TAlbum* const tagF          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MovePurgeF"), QString(), errMsg);
    QVERIFY2(tagF, errMsg.toLatin1().constData());

    QWidget widget;
    AlbumHistory history;

    connectHistorySlots(&history);

    history.addAlbums(QList<Album*>() << tagD, &widget);
    history.addAlbums(QList<Album*>() << tagD << tagE, &widget);
    history.addAlbums(QList<Album*>() << tagF, &widget);

    QVERIFY2(manager->moveTAlbum(tagE, tagF, errMsg), errMsg.toLatin1().constData());

    QVERIFY2(manager->deleteTAlbum(tagE, errMsg), errMsg.toLatin1().constData());

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagF);

    QStringList backwardTitles;
    history.getBackwardHistory(backwardTitles);
    QCOMPARE(backwardTitles, QStringList() << QLatin1String("MovePurgeD"));

    QVERIFY(history.isForwardEmpty());
}

void TestAlbumManager::testAlbumHistoryPurgesOnMergedTAlbum()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagG          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveMergeG"), QString(), errMsg);
    QVERIFY2(tagG, errMsg.toLatin1().constData());
    TAlbum* const tagH          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("MoveMergeH"), QString(), errMsg);
    QVERIFY2(tagH, errMsg.toLatin1().constData());
    TAlbum* const tagG2         = manager->createTAlbum(tagH, QLatin1String("MoveMergeG"), QString(), errMsg);
    QVERIFY2(tagG2, errMsg.toLatin1().constData());

    const int tagGId            = tagG->id();

    QWidget widget;
    AlbumHistory history;

    connectHistorySlots(&history);

    history.addAlbums(QList<Album*>() << tagH, &widget);
    history.addAlbums(QList<Album*>() << tagG << tagG2, &widget);

    QVERIFY2(manager->mergeTAlbum(tagG, tagG2, false, errMsg), errMsg.toLatin1().constData());

    QVERIFY(manager->findTAlbum(tagGId) == nullptr);

    Album* currentAlbum         = nullptr;
    QWidget* currentW           = nullptr;
    history.getCurrentAlbum(&currentAlbum, &currentW);
    QVERIFY(currentAlbum == tagH);

    QVERIFY(history.isBackwardEmpty());
    QVERIFY(history.isForwardEmpty());
}

void TestAlbumManager::testAlbumHistoryPurgesStoredPositions()
{
    AlbumManager* const manager = AlbumManager::instance();

    QString errMsg;
    TAlbum* const tagA          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("PosPurgeA"), QString(), errMsg);
    QVERIFY2(tagA, errMsg.toLatin1().constData());
    TAlbum* const tagB          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("PosPurgeB"), QString(), errMsg);
    QVERIFY2(tagB, errMsg.toLatin1().constData());
    TAlbum* const tagC          = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("PosPurgeC"), QString(), errMsg);
    QVERIFY2(tagC, errMsg.toLatin1().constData());

    AlbumHistory history;

    manager->setCurrentAlbums(QList<Album*>() << tagA << tagB);
    history.slotCurrentChange(ItemInfo());

    manager->setCurrentAlbums(QList<Album*>() << tagC);
    history.slotCurrentChange(ItemInfo());

    QSignalSpy restoreSpy(&history, &AlbumHistory::signalSetCurrent);

    manager->setCurrentAlbums(QList<Album*>() << tagA << tagB);
    history.slotAlbumSelected();
    QCOMPARE(restoreSpy.count(), 1);

    manager->setCurrentAlbums(QList<Album*>() << tagC);
    history.slotAlbumSelected();
    QCOMPARE(restoreSpy.count(), 2);

    history.deleteAlbum(tagA);

    manager->setCurrentAlbums(QList<Album*>() << tagA << tagB);
    history.slotAlbumSelected();
    QCOMPARE(restoreSpy.count(), 2);

    manager->setCurrentAlbums(QList<Album*>() << tagC);
    history.slotAlbumSelected();
    QCOMPARE(restoreSpy.count(), 3);
}

#include "albummanager_utest.moc"
