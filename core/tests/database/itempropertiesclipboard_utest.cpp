/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-25
 * Description : Unit tests for ItemPropertiesClipboard class
 *
 * SPDX-FileCopyrightText: 2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2026 by Madhur Kumar <your_email>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itempropertiesclipboard_utest.h"

// Qt includes

#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QUrl>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>

// Local includes

#include "itempropertiesclipboard.h"
#include "itempropertiespastedialog.h"
#include "coredbaccess.h"
#include "coredb.h"
#include "tagscache.h"
#include "disjointmetadata.h"
#include "dbengineparameters.h"

using namespace Digikam;

ItemPropertiesClipboardTest::ItemPropertiesClipboardTest(QObject* const parent)
    : QObject(parent)
{
}

ItemPropertiesClipboardTest::~ItemPropertiesClipboardTest()
{
}

void ItemPropertiesClipboardTest::initTestCase()
{
    DbEngineParameters db_params
    (
        QString::fromUtf8("QSQLITE"),
        QString::fromUtf8(":memory:"),
        QString::fromUtf8("")
    );

    CoreDbAccess::setParameters(db_params);

    QVERIFY(CoreDbAccess::checkReadyForUse());
}

void ItemPropertiesClipboardTest::cleanupTestCase()
{
}

void ItemPropertiesClipboardTest::testDefaultState()
{
    ItemPropertiesClipboard* const cb = ItemPropertiesClipboard::instance();
    cb->clear();

    QVERIFY(!cb->hasData());
    QCOMPARE(cb->rating(), -1);
    QCOMPARE(cb->colorLabel(), 0);
    QCOMPARE(cb->pickLabel(), 0);
    QVERIFY(!cb->dateTime().isValid());
    QVERIFY(cb->tagPaths().isEmpty());
    QVERIFY(cb->captions().isEmpty());
    QVERIFY(cb->titles().isEmpty());
    QVERIFY(cb->metadataTemplate().isEmpty());
    QVERIFY(cb->formattedText().isEmpty());
}

void ItemPropertiesClipboardTest::testJsonSerialization()
{
    ItemPropertiesClipboard* const cb = ItemPropertiesClipboard::instance();

    QJsonObject root;
    root.insert(QLatin1String("hasData"), true);
    root.insert(QLatin1String("itemName"), QLatin1String("sample.jpg"));
    root.insert(QLatin1String("rating"), 4);
    root.insert(QLatin1String("colorLabel"), 2);
    root.insert(QLatin1String("pickLabel"), 1);
    root.insert(QLatin1String("dateTime"), QLatin1String("2026-11-25T14:30:00"));

    QJsonArray tagsArr;
    tagsArr.append(QLatin1String("Nature"));
    tagsArr.append(QLatin1String("Landscape"));
    root.insert(QLatin1String("tagPaths"), tagsArr);

    QJsonObject captionsObj;
    QJsonObject defaultCaption;
    defaultCaption.insert(QLatin1String("caption"), QLatin1String("Test Scenic View"));
    defaultCaption.insert(QLatin1String("author"), QLatin1String("Test Photographer"));
    captionsObj.insert(QLatin1String("x-default"), defaultCaption);
    root.insert(QLatin1String("captions"), captionsObj);

    root.insert(QLatin1String("templateTitle"), QLatin1String("Creative Commons BY-SA"));

    const QByteArray jsonBytes = QJsonDocument(root).toJson(QJsonDocument::Compact);

    QVERIFY(cb->fromJson(jsonBytes));
    QVERIFY(cb->hasData());
    QCOMPARE(cb->rating(), 4);
    QCOMPARE(cb->colorLabel(), 2);
    QCOMPARE(cb->pickLabel(), 1);
    QCOMPARE(cb->dateTime(), QDateTime::fromString(QLatin1String("2026-11-25T14:30:00"), Qt::ISODate));
    QCOMPARE(cb->tagPaths().count(), 2);
    QCOMPARE(cb->tagPaths().at(0), QLatin1String("Nature"));
    QCOMPARE(cb->tagPaths().at(1), QLatin1String("Landscape"));
    QVERIFY(cb->captions().contains(QLatin1String("x-default")));
    QCOMPARE(cb->captions().value(QLatin1String("x-default")).caption, QLatin1String("Test Scenic View"));
    QCOMPARE(cb->captions().value(QLatin1String("x-default")).author, QLatin1String("Test Photographer"));
    QCOMPARE(cb->metadataTemplate().templateTitle(), QLatin1String("Creative Commons BY-SA"));

    // Round-trip verification

    const QByteArray exportedJson = cb->toJson();
    QVERIFY(!exportedJson.isEmpty());

    cb->clear();
    QVERIFY(!cb->hasData());

    QVERIFY(cb->fromJson(exportedJson));
    QVERIFY(cb->hasData());
    QCOMPARE(cb->rating(), 4);
    QCOMPARE(cb->colorLabel(), 2);
    QCOMPARE(cb->pickLabel(), 1);
    QCOMPARE(cb->tagPaths().count(), 2);
    QCOMPARE(cb->metadataTemplate().templateTitle(), QLatin1String("Creative Commons BY-SA"));
}

void ItemPropertiesClipboardTest::testFormattedTextLabels()
{
    const ItemPropertiesClipboard* const cb = ItemPropertiesClipboard::instance();

    const QString text = cb->formattedText();
    QVERIFY(!text.isEmpty());

    // Verify English stability of labels for external tools/scripts

    QVERIFY(text.contains(QLatin1String("Item: sample.jpg")));
    QVERIFY(text.contains(QLatin1String("Rating: 4 stars")));
    QVERIFY(text.contains(QLatin1String("Labels: Color: 2, Pick: 1")));
    QVERIFY(text.contains(QLatin1String("Date and Time: 2026-11-25T14:30:00")));
    QVERIFY(text.contains(QLatin1String("Tags: Nature, Landscape")));
    QVERIFY(text.contains(QLatin1String("Comment: Test Scenic View")));
    QVERIFY(text.contains(QLatin1String("Template: Creative Commons BY-SA")));
}

void ItemPropertiesClipboardTest::testClipboardMimeInterplay()
{
    // Test custom MIME type identifier

    QCOMPARE(ItemPropertiesClipboard::itemPropertiesMimeType(),
             QString::fromLatin1("application/x-digikam-itemproperties"));

    QClipboard* const clipboard = QApplication::clipboard();
    QVERIFY(clipboard != nullptr);

    // 1. Simulate standard album item copy (QMimeData with URLs and cut-selection flag)

    QMimeData* const originalMime = new QMimeData();
    QList<QUrl> urls;
    urls << QUrl::fromLocalFile(QLatin1String("/tmp/sample1.jpg"));
    urls << QUrl::fromLocalFile(QLatin1String("/tmp/sample2.jpg"));
    originalMime->setUrls(urls);
    originalMime->setData(QLatin1String("application/x-kde-cutselection"), QByteArray("0"));
    clipboard->setMimeData(originalMime);

    QVERIFY(clipboard->mimeData()->hasUrls());
    QCOMPARE(clipboard->mimeData()->urls().count(), 2);
    QVERIFY(clipboard->mimeData()->hasFormat(QLatin1String("application/x-kde-cutselection")));

    // 2. Perform properties copy preserving clipboard contents

    const ItemPropertiesClipboard* const cb = ItemPropertiesClipboard::instance();
    QMimeData* const newMime                = new QMimeData();

    if (clipboard->mimeData()->hasUrls())
    {
        newMime->setUrls(clipboard->mimeData()->urls());
    }

    if (clipboard->mimeData()->hasFormat(QLatin1String("application/x-kde-cutselection")))
    {
        newMime->setData(QLatin1String("application/x-kde-cutselection"),
                         clipboard->mimeData()->data(QLatin1String("application/x-kde-cutselection")));
    }

    newMime->setData(ItemPropertiesClipboard::itemPropertiesMimeType(), cb->toJson());
    newMime->setText(cb->formattedText());

    clipboard->setMimeData(newMime);

    // 3. Verify all MIME formats coexist properly

    const QMimeData* const currentMime = clipboard->mimeData();
    QVERIFY(currentMime->hasUrls());
    QCOMPARE(currentMime->urls().count(), 2);
    QCOMPARE(currentMime->urls().at(0).toLocalFile(), QLatin1String("/tmp/sample1.jpg"));
    QVERIFY(currentMime->hasFormat(QLatin1String("application/x-kde-cutselection")));
    QVERIFY(currentMime->hasFormat(ItemPropertiesClipboard::itemPropertiesMimeType()));
    QVERIFY(currentMime->hasText());
    QVERIFY(currentMime->text().contains(QLatin1String("Rating: 4 stars")));
}

void ItemPropertiesClipboardTest::testTagsCacheTranslation()
{
    TagsCache* const tagsCache = TagsCache::instance();
    QVERIFY(tagsCache != nullptr);

    const int tagId = tagsCache->createTag(QLatin1String("Travel/Europe/Paris"));
    QVERIFY(tagId > 0);

    const QString tagPath = tagsCache->tagPath(tagId);
    QCOMPARE(tagPath, QLatin1String("/Travel/Europe/Paris"));

    const QString tagPathNoSlash = tagsCache->tagPath(tagId, TagsCache::NoLeadingSlash);
    QCOMPARE(tagPathNoSlash, QLatin1String("Travel/Europe/Paris"));

    const int resolvedId = tagsCache->tagForPath(tagPath);
    QCOMPARE(resolvedId, tagId);
}

void ItemPropertiesClipboardTest::testSelectivePasteHub()
{
    DisjointMetadata hub;
    QCOMPARE(hub.rating(), -1);
    QCOMPARE(hub.colorLabel(), -1);
    QCOMPARE(hub.pickLabel(), -1);

    // Test selective rating application

    ItemPropertiesPasteDialog::PasteOptions ratingOnlyOpts;
    ratingOnlyOpts.pasteRating             = true;
    ratingOnlyOpts.pasteLabels             = false;
    ratingOnlyOpts.pasteDateTime           = false;
    ratingOnlyOpts.pasteTags               = false;
    ratingOnlyOpts.pasteTitlesAndComments  = false;
    ratingOnlyOpts.pasteTemplate           = false;

    if (ratingOnlyOpts.pasteRating)
    {
        hub.setRating(5);
    }

    QCOMPARE(hub.rating(), 5);
    QCOMPARE(hub.colorLabel(), -1);
    QCOMPARE(hub.pickLabel(), -1);

    // Test selective labels application

    DisjointMetadata hubLabels;
    ItemPropertiesPasteDialog::PasteOptions labelsOnlyOpts;
    labelsOnlyOpts.pasteRating             = false;
    labelsOnlyOpts.pasteLabels             = true;

    if (labelsOnlyOpts.pasteLabels)
    {
        hubLabels.setColorLabel(3);
        hubLabels.setPickLabel(2);
    }

    QCOMPARE(hubLabels.colorLabel(), 3);
    QCOMPARE(hubLabels.pickLabel(), 2);
    QCOMPARE(hubLabels.rating(), -1);
}

QTEST_MAIN(ItemPropertiesClipboardTest)

#include "moc_itempropertiesclipboard_utest.cpp"
