/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-23
 * Description : Clipboard for copying and pasting item properties
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itempropertiesclipboard.h"

// Qt includes

#include <QGlobalStatic>
#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

// Local includes

#include "digikam_debug.h"
#include "coredbaccess.h"
#include "itemcomments.h"
#include "tagscache.h"
#include "disjointmetadata.h"
#include "fileactionmngr.h"
#include "itempropertiespastedialog.h"

namespace Digikam
{

class ItemPropertiesClipboard::Private
{
public:

    Private() = default;

    bool        hasData          = false;
    int         rating           = -1;
    int         colorLabel       = 0;
    int         pickLabel        = 0;
    QDateTime   dateTime;
    QStringList tagPaths;
    CaptionsMap captions;
    CaptionsMap titles;
    Template    metadataTemplate;
    QString     itemName;
};

class Q_DECL_HIDDEN ItemPropertiesClipboardCreator
{
public:

    ItemPropertiesClipboard object;
};

Q_GLOBAL_STATIC(ItemPropertiesClipboardCreator, creator)

QString ItemPropertiesClipboard::itemPropertiesMimeType()
{
    return QLatin1String("application/x-digikam-itemproperties");
}

ItemPropertiesClipboard* ItemPropertiesClipboard::instance()
{
    return &creator->object;
}

ItemPropertiesClipboard::ItemPropertiesClipboard()
    : QObject(),
      d      (new Private)
{
}

ItemPropertiesClipboard::~ItemPropertiesClipboard()
{
    delete d;
}

bool ItemPropertiesClipboard::hasData() const
{
    return d->hasData;
}

void ItemPropertiesClipboard::clear()
{
    d->rating           = -1;
    d->colorLabel       = 0;
    d->pickLabel        = 0;
    d->dateTime         = QDateTime();
    d->tagPaths.clear();
    d->captions.clear();
    d->titles.clear();
    d->metadataTemplate = Template();
    d->itemName.clear();
    d->hasData          = false;

    Q_EMIT signalClipboardChanged(false);
}

QByteArray ItemPropertiesClipboard::toJson() const
{
    QJsonObject obj;
    obj[QLatin1String("hasData")]    = d->hasData;
    obj[QLatin1String("itemName")]   = d->itemName;
    obj[QLatin1String("rating")]     = d->rating;
    obj[QLatin1String("colorLabel")] = d->colorLabel;
    obj[QLatin1String("pickLabel")]  = d->pickLabel;

    if (d->dateTime.isValid())
    {
        obj[QLatin1String("dateTime")] = d->dateTime.toString(Qt::ISODate);
    }

    obj[QLatin1String("tagPaths")]   = QJsonArray::fromStringList(d->tagPaths);

    QJsonObject captionsObj;

    for (auto it = d->captions.constBegin() ; it != d->captions.constEnd() ; ++it)
    {
        QJsonObject c;
        c[QLatin1String("caption")]  = it.value().caption;
        c[QLatin1String("author")]   = it.value().author;

        if (it.value().date.isValid())
        {
            c[QLatin1String("date")] = it.value().date.toString(Qt::ISODate);
        }

        captionsObj[it.key()]        = c;
    }

    obj[QLatin1String("captions")]   = captionsObj;

    QJsonObject titlesObj;

    for (auto it = d->titles.constBegin() ; it != d->titles.constEnd() ; ++it)
    {
        QJsonObject t;
        t[QLatin1String("caption")]  = it.value().caption;
        t[QLatin1String("author")]   = it.value().author;

        if (it.value().date.isValid())
        {
            t[QLatin1String("date")] = it.value().date.toString(Qt::ISODate);
        }

        titlesObj[it.key()]          = t;
    }

    obj[QLatin1String("titles")]     = titlesObj;

    if (!d->metadataTemplate.templateTitle().isEmpty() || !d->metadataTemplate.isEmpty())
    {
        obj[QLatin1String("templateTitle")] = d->metadataTemplate.templateTitle();
    }

    return QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

bool ItemPropertiesClipboard::fromJson(const QByteArray& data)
{
    const QJsonDocument doc = QJsonDocument::fromJson(data);

    if (!doc.isObject())
    {
        return false;
    }

    const QJsonObject obj = doc.object();
    clear();

    d->hasData    = obj.value(QLatin1String("hasData")).toBool(false);
    d->itemName   = obj.value(QLatin1String("itemName")).toString();
    d->rating     = obj.value(QLatin1String("rating")).toInt(-1);
    d->colorLabel = obj.value(QLatin1String("colorLabel")).toInt(0);
    d->pickLabel  = obj.value(QLatin1String("pickLabel")).toInt(0);

    if (obj.contains(QLatin1String("dateTime")))
    {
        d->dateTime = QDateTime::fromString(obj.value(QLatin1String("dateTime")).toString(), Qt::ISODate);
    }

    const QJsonArray tagsArr = obj.value(QLatin1String("tagPaths")).toArray();

    for (const auto& val : tagsArr)
    {
        d->tagPaths << val.toString();
    }

    const QJsonObject captionsObj = obj.value(QLatin1String("captions")).toObject();

    for (auto it = captionsObj.constBegin() ; it != captionsObj.constEnd() ; ++it)
    {
        const QJsonObject c = it.value().toObject();
        CaptionValues cv;
        cv.caption          = c.value(QLatin1String("caption")).toString();
        cv.author           = c.value(QLatin1String("author")).toString();

        if (c.contains(QLatin1String("date")))
        {
            cv.date = QDateTime::fromString(c.value(QLatin1String("date")).toString(), Qt::ISODate);
        }

        d->captions.insert(it.key(), cv);
    }

    const QJsonObject titlesObj = obj.value(QLatin1String("titles")).toObject();

    for (auto it = titlesObj.constBegin() ; it != titlesObj.constEnd() ; ++it)
    {
        const QJsonObject t = it.value().toObject();
        CaptionValues cv;
        cv.caption          = t.value(QLatin1String("caption")).toString();
        cv.author           = t.value(QLatin1String("author")).toString();

        if (t.contains(QLatin1String("date")))
        {
            cv.date = QDateTime::fromString(t.value(QLatin1String("date")).toString(), Qt::ISODate);
        }

        d->titles.insert(it.key(), cv);
    }

    if (obj.contains(QLatin1String("templateTitle")))
    {
        d->metadataTemplate.setTemplateTitle(obj.value(QLatin1String("templateTitle")).toString());
    }

    Q_EMIT signalClipboardChanged(d->hasData);

    return true;
}

QString ItemPropertiesClipboard::formattedText() const
{
    if (!d->hasData)
    {
        return QString();
    }

    QStringList lines;

    if (!d->itemName.isEmpty())
    {
        lines << QString::fromLatin1("Item: %1").arg(d->itemName);
    }

    if (d->rating >= 0)
    {
        lines << QString::fromLatin1("Rating: %1 %2")
                 .arg(d->rating)
                 .arg((d->rating == 1) ? QLatin1String("star") : QLatin1String("stars"));
    }

    if ((d->colorLabel > 0) || (d->pickLabel > 0))
    {
        QStringList labels;

        if (d->colorLabel > 0)
        {
            labels << QString::fromLatin1("Color: %1").arg(d->colorLabel);
        }

        if (d->pickLabel > 0)
        {
            labels << QString::fromLatin1("Pick: %1").arg(d->pickLabel);
        }

        lines << QString::fromLatin1("Labels: %1").arg(labels.join(QLatin1String(", ")));
    }

    if (d->dateTime.isValid())
    {
        lines << QString::fromLatin1("Date and Time: %1").arg(d->dateTime.toString(Qt::ISODate));
    }

    if (!d->tagPaths.isEmpty())
    {
        lines << QString::fromLatin1("Tags: %1").arg(d->tagPaths.join(QLatin1String(", ")));
    }

    if (!d->titles.isEmpty())
    {
        for (auto it = d->titles.constBegin() ; it != d->titles.constEnd() ; ++it)
        {
            lines << QString::fromLatin1("Title: %1").arg(it.value().caption);
        }
    }

    if (!d->captions.isEmpty())
    {
        for (auto it = d->captions.constBegin() ; it != d->captions.constEnd() ; ++it)
        {
            lines << QString::fromLatin1("Comment: %1").arg(it.value().caption);
        }
    }

    if (!d->metadataTemplate.templateTitle().isEmpty() || !d->metadataTemplate.isEmpty())
    {
        lines << QString::fromLatin1("Template: %1").arg(d->metadataTemplate.templateTitle());
    }

    return lines.join(QLatin1Char('\n'));
}

void ItemPropertiesClipboard::copy(const ItemInfo& info)
{
    if (info.isNull())
    {
        return;
    }

    d->rating            = info.rating();
    d->colorLabel        = info.colorLabel();
    d->pickLabel         = info.pickLabel();
    d->dateTime          = info.dateTime();
    d->tagPaths          = TagsCache::instance()->tagPaths(info.tagIds(),
                                                           TagsCache::IncludeLeadingSlash,
                                                           TagsCache::NoHiddenTags);

    CoreDbAccess access;
    ItemComments cmnts   = info.imageComments(access);
    d->captions          = cmnts.toCaptionsMap();
    d->titles            = cmnts.toCaptionsMap(DatabaseComment::Title);
    d->metadataTemplate  = info.metadataTemplate();
    d->itemName          = info.name();
    d->hasData           = true;

    QClipboard* const clipboard = QApplication::clipboard();

    if (clipboard)
    {
        const QMimeData* const currentMime = clipboard->mimeData(QClipboard::Clipboard);
        QMimeData* const mimeData          = new QMimeData();

        // Preserve existing file URLs and cut selection from standard copy/cut

        if (currentMime)
        {
            if (currentMime->hasUrls())
            {
                mimeData->setUrls(currentMime->urls());
            }

            if (currentMime->hasFormat(QLatin1String("application/x-kde-cutselection")))
            {
                mimeData->setData(QLatin1String("application/x-kde-cutselection"),
                                  currentMime->data(QLatin1String("application/x-kde-cutselection")));
            }
        }

        mimeData->setData(itemPropertiesMimeType(), toJson());

        const QString text = formattedText();

        if (!text.isEmpty())
        {
            mimeData->setText(text);
        }

        clipboard->setMimeData(mimeData, QClipboard::Clipboard);
    }

    qCDebug(DIGIKAM_GENERAL_LOG) << "ItemPropertiesClipboard: Copied properties from item"
                                 << info.name()
                                 << "Rating:" << d->rating
                                 << "Color:" << d->colorLabel
                                 << "Pick:" << d->pickLabel
                                 << "Tags count:" << d->tagPaths.count()
                                 << "Captions count:" << d->captions.count()
                                 << "Titles count:" << d->titles.count();

    Q_EMIT signalClipboardChanged(true);
}

void ItemPropertiesClipboard::copyAsText(const ItemInfo& info)
{
    copy(info);

    QClipboard* const clipboard = QApplication::clipboard();

    if (clipboard)
    {
        const QString text = formattedText();

        if (!text.isEmpty())
        {
            clipboard->setText(text, QClipboard::Clipboard);
        }
    }
}

void ItemPropertiesClipboard::paste(const QList<ItemInfo>& targets,
                                    QWidget* const parent,
                                    const QString& destinationTitle)
{
    if (!d->hasData || targets.isEmpty())
    {
        return;
    }

    ItemPropertiesPasteDialog dialog(parent);
    dialog.setTargetInfo(targets.count(), destinationTitle);

    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    const ItemPropertiesPasteDialog::PasteOptions opts = dialog.options();

    if (!opts.hasAny())
    {
        return;
    }

    DisjointMetadata* const hub = new DisjointMetadata();

    if (opts.pasteRating)
    {
        hub->setRating(d->rating);
    }

    if (opts.pasteLabels)
    {
        hub->setColorLabel(d->colorLabel);
        hub->setPickLabel(d->pickLabel);
    }

    if (opts.pasteDateTime && d->dateTime.isValid())
    {
        hub->setDateTime(d->dateTime);
    }

    if (opts.pasteTitlesAndComments)
    {
        hub->setTitles(d->titles);
        hub->setComments(d->captions);
    }

    if (opts.pasteTemplate && (!d->metadataTemplate.isEmpty() || !d->metadataTemplate.templateTitle().isEmpty()))
    {
        hub->setMetadataTemplate(d->metadataTemplate);
    }

    if (opts.pasteTags && !d->tagPaths.isEmpty())
    {
        const QList<int> tagIds = TagsCache::instance()->getOrCreateTags(d->tagPaths);

        for (int tagId : std::as_const(tagIds))
        {
            hub->setTag(tagId);
        }
    }

    qCDebug(DIGIKAM_GENERAL_LOG) << "ItemPropertiesClipboard: Pasting selected properties to"
                                 << targets.count() << "target items";

    // Note on object lifetime:
    // FileActionMngr::applyMetadata passes ownership of 'hub' to
    // FileActionMngrDatabaseWorker::applyMetadata, which uses the single instance
    // across all batch targets and deletes it after writing.

    FileActionMngr::instance()->applyMetadata(targets, hub);
}

int ItemPropertiesClipboard::rating() const
{
    return d->rating;
}

int ItemPropertiesClipboard::colorLabel() const
{
    return d->colorLabel;
}

int ItemPropertiesClipboard::pickLabel() const
{
    return d->pickLabel;
}

QDateTime ItemPropertiesClipboard::dateTime() const
{
    return d->dateTime;
}

QStringList ItemPropertiesClipboard::tagPaths() const
{
    return d->tagPaths;
}

CaptionsMap ItemPropertiesClipboard::captions() const
{
    return d->captions;
}

CaptionsMap ItemPropertiesClipboard::titles() const
{
    return d->titles;
}

Template ItemPropertiesClipboard::metadataTemplate() const
{
    return d->metadataTemplate;
}

} // namespace Digikam

#include "moc_itempropertiesclipboard.cpp"
