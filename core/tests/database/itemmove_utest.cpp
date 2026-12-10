/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Description : Regression test for album grouping after an item move
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

// Qt includes

#include <QDir>
#include <QPersistentModelIndex>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// Local includes

#include "albummanager.h"
#include "collectionlocation.h"
#include "collectionmanager.h"
#include "coredb.h"
#include "coredbaccess.h"
#include "coredbchangesets.h"
#include "coredbsearchxml.h"
#include "dbengineparameters.h"
#include "facedbaccess.h"
#include "itemalbummodel.h"
#include "itemfiltermodel.h"
#include "itemmodel.h"
#include "scancontroller.h"
#include "similaritydbaccess.h"
#include "thumbsdbaccess.h"

using namespace Digikam;

class ItemMoveTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    void initTestCase();
    void cleanupTestCase();
    void regroupAfterMove_data();
    void regroupAfterMove();

private:

    QTemporaryDir m_dir;
    int           m_source         = -1;
    int           m_reference      = -1;
    int           m_destination    = -1;
    qlonglong     m_referenceImage = -1;
};

void ItemMoveTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());

    const QString collection = m_dir.filePath(QLatin1String("collection"));
    QVERIFY(QDir().mkpath(collection + QLatin1String("/Source")));
    QVERIFY(QDir().mkpath(collection + QLatin1String("/Reference")));
    QVERIFY(QDir().mkpath(collection + QLatin1String("/Destination")));

    const auto params = DbEngineParameters::parametersForSQLiteDefaultFile(m_dir.path());
    QVERIFY(AlbumManager::instance()->setDatabase(params, false, collection));
    AlbumManager::instance()->startScan();

    const auto location = CollectionManager::instance()->locationForAlbumRootPath(collection);
    QVERIFY(!location.isNull());

    CoreDbAccess access;
    m_source      = access.db()->addAlbum(location.id(), QLatin1String("/Source"), QString(), QDate(), QString());
    m_reference   = access.db()->addAlbum(location.id(), QLatin1String("/Reference"), QString(), QDate(), QString());
    m_destination = access.db()->addAlbum(location.id(), QLatin1String("/Destination"), QString(), QDate(), QString());
    QVERIFY(m_source > 0);
    QVERIFY(m_reference > m_source);
    QVERIFY(m_destination > m_reference);

    m_referenceImage = access.db()->addItem(m_reference, QLatin1String("a.png"), DatabaseItem::Visible,
                                            DatabaseItem::Image, QDateTime::currentDateTime(), 1, QString());
    QVERIFY(m_referenceImage > 0);
}

void ItemMoveTest::cleanupTestCase()
{
    ScanController::instance()->shutDown();
    AlbumManager::instance()->cleanUp();
    CoreDbAccess::cleanUpDatabase();
    ThumbsDbAccess::cleanUpDatabase();
    FaceDbAccess::cleanUpDatabase();
    SimilarityDbAccess::cleanUpDatabase();
}

void ItemMoveTest::regroupAfterMove_data()
{
    QTest::addColumn<bool>("mergeSections");
    QTest::newRow("move-into-reference-album") << true;
    QTest::newRow("move-and-rename-during-a-listing") << false;
}

void ItemMoveTest::regroupAfterMove()
{
    QFETCH(bool, mergeSections);

    const QString sourceName     = QLatin1String("z.png");
    const QString destination    = mergeSections ? QLatin1String("/Reference") : QLatin1String("/Destination");
    const QString targetName     = mergeSections ? sourceName : QStringLiteral("renamed.png");
    const int targetAlbum        = mergeSections ? m_reference : m_destination;

    const qlonglong movedId = CoreDbAccess().db()->addItem(m_source, sourceName, DatabaseItem::Visible,
                                                          DatabaseItem::Image, QDateTime::currentDateTime(), 1, QString());
    QVERIFY(movedId > 0);

    SearchXmlWriter query;
    query.writeGroup();
    query.writeField(QLatin1String("imageid"), SearchXml::OneOf);
    query.writeValue(QList<qlonglong>{ m_referenceImage, movedId });
    query.finishField();
    query.finishGroup();
    query.finish();

    SAlbum* const search = AlbumManager::instance()->createSAlbum(QString::number(m_referenceImage),
                                                                 DatabaseSearch::DuplicatesSearch, query.xml());
    QVERIFY(search);

    ItemAlbumModel items(nullptr);
    ItemFilterModel results;
    results.setSourceItemModel(&items);
    results.setCategorizationMode(ItemSortSettings::CategoryByAlbum);
    results.setSortRole(ItemSortSettings::SortByFileName);
    results.sort(0);
    items.setWatchFlags(results.suggestedWatchFlags());
    items.openAlbum({ search });

    QTRY_COMPARE(results.rowCount(), 2);
    QCOMPARE(results.index(0, 0).data(ItemFilterModel::CategoryAlbumIdRole).toInt(), m_source);
    const QPersistentModelIndex movedIndex(items.indexForImageId(movedId));
    bool notifiedWithDestination = false;

    connect(&items, &ItemModel::imageChange, &items, [&](const ImageChangeset& changeset)
    {
        if (changeset.containsImage(movedId) && (items.imageInfo(movedIndex).albumId() == targetAlbum))
        {
            notifiedWithDestination = true;
        }
    });

    if (!mergeSections)
    {
        QVERIFY(QMetaObject::invokeMethod(&items, "incrementalRefresh", Qt::DirectConnection));
    }

    CoreDbAccess().db()->moveItem(m_source, sourceName, targetAlbum, targetName);
    QTRY_VERIFY(notifiedWithDestination);
    QTRY_COMPARE(items.imageId(results.mapToSource(results.index(0, 0))), m_referenceImage);
    QCOMPARE(results.rowCount(), 2);
    QCOMPARE(results.index(0, 0).data(ItemFilterModel::CategoryAlbumIdRole).toInt(), m_reference);
    QCOMPARE(results.index(1, 0).data(ItemFilterModel::CategoryAlbumIdRole).toInt(), targetAlbum);
    QVERIFY(movedIndex.isValid());

    const ItemInfo moved = items.imageInfo(items.indexForImageId(movedId));
    QCOMPARE(moved.name(), targetName);
    QCOMPARE(moved.filePath(), m_dir.filePath(QLatin1String("collection") + destination + QLatin1Char('/') + targetName));
}

QTEST_MAIN(ItemMoveTest)

#include "itemmove_utest.moc"
