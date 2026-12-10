/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-12-03
 * Description : unit test for the sidebar tag filter check-state restoration
 *
 * SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "tagfilterview_utest.h"

// Qt includes

#include <QDir>
#include <QMap>
#include <QMetaObject>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStringList>
#include <QTime>
#include <QTest>

// KDE includes

#include <KConfigGroup>
#include <KSharedConfig>

// Local includes

#include "album.h"
#include "albummanager.h"
#include "albummodel.h"
#include "coredb.h"
#include "coredbaccess.h"
#include "dbengineparameters.h"
#include "digikam_debug.h"
#include "dtestdatadir.h"
#include "facedbaccess.h"
#include "scancontroller.h"
#include "tagfilterview.h"
#include "thumbsdbaccess.h"

using namespace Digikam;

QTEST_MAIN(TestTagFilterView)

namespace
{

// The sidebar tag filter takes its config group from its object name and its
// check-state entries without a prefix.

const QString sidebarConfigGroup  = QLatin1String("ItemIconViewTagFilterView");
const QString restoreCheckedKey   = QLatin1String("RestoreChecked");
const QString checkedKey          = QLatin1String("Checked");
const QString partiallyCheckedKey = QLatin1String("PartiallyChecked");

// Save and later restore the whole sidebar config group (check-state entries
// plus everything else the view's saveState writes), so a test run leaves the
// real saved state untouched. The snapshot uses the raw string entry map: a
// typed readEntry(key, QVariant()) does not round-trip values on KF6.

auto preserveSidebarConfig()
{
    KConfigGroup group = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    const QMap<QString, QString> saved = group.entryMap();

    return qScopeGuard([saved]()
    {
        KConfigGroup restored = KSharedConfig::openConfig()->group(sidebarConfigGroup);

        for (const QString& key : restored.keyList())
        {
            if (!saved.contains(key))
            {
                restored.deleteEntry(key);
            }
        }

        for (auto it = saved.constBegin() ; it != saved.constEnd() ; ++it)
        {
            restored.writeEntry(it.key(), it.value());
        }
    });
}

// Build the same stack the right sidebar uses: a checkable, tristate tag model
// shown by a TagFilterView whose config group comes from its object name.

void setupSidebarStack(TagModel& model, TagFilterView& view)
{
    model.setAddExcludeTristate(true);
    view.setObjectName(sidebarConfigGroup);
}

class CheckedTagsRecorder : public QObject
{
    Q_OBJECT

public:

    int emissions = 0;
    QList<TAlbum*> included;
    QList<TAlbum*> excluded;

public Q_SLOTS:

    void record(const QList<TAlbum*>& in, const QList<TAlbum*>& ex)
    {
        ++emissions;
        included = in;
        excluded = ex;
    }
};

} // namespace

void TestTagFilterView::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);

    const QString suffix = QLatin1String("tagfilterview-utest-")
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

    AlbumManager::instance()->startScan();

    QVERIFY2(AlbumManager::instance()->findTAlbum(0) != nullptr,
             "Root tag album is missing after scan");
}

void TestTagFilterView::cleanupTestCase()
{
    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();
    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();

    QDir dir(m_dbPath);
    dir.removeRecursively();
}

void TestTagFilterView::init()
{
    AlbumManager* const manager = AlbumManager::instance();
    QString error;

    m_checkStateParent     = manager->createTAlbum(manager->findTAlbum(0), QLatin1String("SidebarCheckStateParent"),
                                                   QString(), error);
    QVERIFY2(m_checkStateParent, qPrintable(error));
    m_checkStateChild      = manager->createTAlbum(m_checkStateParent, QLatin1String("SidebarCheckStateChild"),
                                                   QString(), error);
    QVERIFY2(m_checkStateChild, qPrintable(error));
    m_checkStateGrandchild = manager->createTAlbum(m_checkStateChild, QLatin1String("SidebarCheckStateGrandchild"),
                                                   QString(), error);
    QVERIFY2(m_checkStateGrandchild, qPrintable(error));
}

void TestTagFilterView::cleanup()
{
    if (m_checkStateParent)
    {
        QString error;
        const bool removed = AlbumManager::instance()->deleteTAlbum(m_checkStateParent, error);
        m_checkStateParent     = nullptr;
        m_checkStateChild      = nullptr;
        m_checkStateGrandchild = nullptr;
        QVERIFY2(removed, qPrintable(error));
    }
}

void TestTagFilterView::testRestoresCheckedTag()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey,   true);
    group.writeEntry(checkedKey,          QStringList() << QString::number(m_checkStateGrandchild->id()));
    group.writeEntry(partiallyCheckedKey, QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    view.loadState();

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::Checked);
}

void TestTagFilterView::testRestoresPartiallyCheckedTag()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey,   true);
    group.writeEntry(checkedKey,          QStringList());
    group.writeEntry(partiallyCheckedKey, QStringList() << QString::number(m_checkStateGrandchild->id()));

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    view.loadState();

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::PartiallyChecked);
}

void TestTagFilterView::testRestoreDisabledByDefault()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.deleteEntry(restoreCheckedKey);
    group.writeEntry(checkedKey,          QStringList() << QString::number(m_checkStateGrandchild->id()));
    group.writeEntry(partiallyCheckedKey, QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    view.loadState();

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::Unchecked);
}

void TestTagFilterView::testRestoreNotificationCount()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey, true);
    group.writeEntry(checkedKey, QStringList() << QString::number(m_checkStateParent->id())
                                                << QString::number(m_checkStateGrandchild->id()));
    group.writeEntry(partiallyCheckedKey, QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    // The sidebar model is non-recursive by default; make it recursive so the
    // saved ancestor's cascade reaches the saved descendant and the restore
    // dedup guard is observable on this path.

    model.setRecursive(true);

    QSignalSpy spy(&model, &TagModel::checkStateChanged);

    view.loadState();

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::Checked);

    // Intentionally pinned: 3 emissions, all from the saved parent's recursive
    // cascade; the separately saved descendant is not re-emitted on top.

    QCOMPARE(spy.count(), 3);
}

void TestTagFilterView::testRestoreNotificationCountNonRecursive()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey, true);
    group.writeEntry(checkedKey, QStringList() << QString::number(m_checkStateParent->id())
                                                << QString::number(m_checkStateGrandchild->id()));
    group.writeEntry(partiallyCheckedKey, QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    QSignalSpy spy(&model, &TagModel::checkStateChanged);

    view.loadState();

    // The production sidebar model is non-recursive: each saved node emits
    // once and there is no cascade, so the production-exact pin is 2.

    QCOMPARE(spy.count(), 2);
}

void TestTagFilterView::testRestoreEmitsCheckedTagsChanged()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey,   true);
    group.writeEntry(checkedKey,          QStringList() << QString::number(m_checkStateGrandchild->id()));
    group.writeEntry(partiallyCheckedKey, QStringList() << QString::number(m_checkStateChild->id()));

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    CheckedTagsRecorder recorder;
    connect(&view, SIGNAL(checkedTagsChanged(QList<TAlbum*>,QList<TAlbum*>)),
            &recorder, SLOT(record(QList<TAlbum*>,QList<TAlbum*>)));

    view.loadState();

    QVERIFY(recorder.emissions > 0);
    QVERIFY(recorder.included.contains(m_checkStateGrandchild));
    QVERIFY(recorder.excluded.contains(m_checkStateChild));
}

void TestTagFilterView::testSaveStateWritesCheckStateEntries()
{
    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey,   true);
    group.writeEntry(checkedKey,          QStringList() << QString::number(m_checkStateGrandchild->id()));
    group.writeEntry(partiallyCheckedKey, QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    // The persisted RestoreChecked entry is what enables restoration on the
    // sidebar path: the context-menu action sets the flag, saveState persists it.

    view.loadState();

    QCOMPARE(model.checkState(m_checkStateGrandchild), Qt::Checked);

    model.setCheckState(m_checkStateChild, Qt::PartiallyChecked);

    view.saveState();

    KConfigGroup saved = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    QCOMPARE(saved.readEntry(restoreCheckedKey, false), true);
    QCOMPARE(saved.readEntry(checkedKey, QStringList()),
             QStringList() << QString::number(m_checkStateGrandchild->id()));
    QCOMPARE(saved.readEntry(partiallyCheckedKey, QStringList()),
             QStringList() << QString::number(m_checkStateChild->id()));
}

void TestTagFilterView::testRestoreLateTag()
{
    verifyRestoreLateTag(Qt::Checked);
}

void TestTagFilterView::testRestoreLatePartialTag()
{
    verifyRestoreLateTag(Qt::PartiallyChecked);
}

void TestTagFilterView::verifyRestoreLateTag(Qt::CheckState expectedState)
{
    AlbumManager* const manager = AlbumManager::instance();

    const int tagId = CoreDbAccess().db()->addTag(m_checkStateParent->id(), QLatin1String("SidebarLateTag"),
                                                  QString(), 0);
    QVERIFY2(tagId > 0, "Could not add the late tag to the database");
    QVERIFY2(!manager->findTAlbum(tagId), "The late tag was already in the model");

    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey,   true);
    group.writeEntry(checkedKey,          (expectedState == Qt::Checked) ? QStringList() << QString::number(tagId)
                                                                         : QStringList());
    group.writeEntry(partiallyCheckedKey, (expectedState == Qt::PartiallyChecked) ? QStringList() << QString::number(tagId)
                                                                                  : QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    view.loadState();

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    TAlbum* const tag = manager->findTAlbum(tagId);
    QVERIFY2(tag, "The late tag did not arrive in the model");

    QCOMPARE(model.checkState(tag), expectedState);
}

void TestTagFilterView::testLateRemovalKeepsPendingRestore()
{
    AlbumManager* const manager = AlbumManager::instance();

    const int tagId = CoreDbAccess().db()->addTag(m_checkStateParent->id(), QLatin1String("SidebarPendingTag"),
                                                  QString(), 0);
    QVERIFY2(tagId > 0, "Could not add the pending tag to the database");

    const auto configGuard = preserveSidebarConfig();
    KConfigGroup group     = KSharedConfig::openConfig()->group(sidebarConfigGroup);
    group.writeEntry(restoreCheckedKey,   true);
    group.writeEntry(checkedKey,          QStringList() << QString::number(tagId));
    group.writeEntry(partiallyCheckedKey, QStringList());

    TagModel model(AbstractAlbumModel::IgnoreRootAlbum);
    TagFilterView view(nullptr, &model);
    setupSidebarStack(model, view);

    view.loadState();

    // Remove an existing tag while the saved id is still pending: the removal
    // reaches the view through rowsAboutToBeRemoved and must not disturb the
    // pending restore.

    QString error;
    QVERIFY2(manager->deleteTAlbum(m_checkStateChild, error), qPrintable(error));
    m_checkStateChild      = nullptr;
    m_checkStateGrandchild = nullptr;

    QMetaObject::invokeMethod(manager, "scanTAlbums");

    TAlbum* const tag = manager->findTAlbum(tagId);
    QVERIFY2(tag, "The pending tag did not arrive in the model");

    QCOMPARE(model.checkState(tag), Qt::Checked);
}

#include "tagfilterview_utest.moc"
