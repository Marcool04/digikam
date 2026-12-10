/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2026-11-27
 * Description : Clipboard for copying and pasting image metadata tags
 *
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "itemmetadataclipboard.h"

// Qt includes

#include <QFile>
#include <QGlobalStatic>
#include <QMimeDatabase>
#include <QUrl>
#include <QApplication>
#include <QClipboard>
#include <QMimeData>

// KDE includes

#include <klocalizedstring.h>

// Local includes

#include "digikam_debug.h"
#include "itemmetadatapastedialog.h"
#include "fileactionprogress.h"
#include "iteminfotasksplitter.h"
#include "itemattributeswatch.h"
#include "itemposition.h"
#include "metaenginesettings.h"
#include "template.h"

namespace Digikam
{

class Q_DECL_HIDDEN ItemMetadataClipboard::Private
{
public:

    Private() = default;

public:

    bool               hasData = false;
    MetaEngineData     sourceData;
    DMetadata::TagsMap tagsMap;
    QString            sourceFilePath;
};

class Q_DECL_HIDDEN ItemMetadataClipboardCreator
{
public:

    ItemMetadataClipboard object;
};

Q_GLOBAL_STATIC(ItemMetadataClipboardCreator, creator)

ItemMetadataClipboard* ItemMetadataClipboard::instance()
{
    return &creator->object;
}

ItemMetadataClipboard::ItemMetadataClipboard()
    : QObject(),
      d      (new Private)
{
}

ItemMetadataClipboard::~ItemMetadataClipboard()
{
    delete d;
}

bool ItemMetadataClipboard::hasData() const
{
    return d->hasData;
}

void ItemMetadataClipboard::clear()
{
    d->hasData        = false;
    d->sourceData     = MetaEngineData();
    d->tagsMap.clear();
    d->sourceFilePath.clear();

    Q_EMIT signalClipboardChanged(false);
}

DMetadata::TagsMap ItemMetadataClipboard::metadataTags() const
{
    return d->tagsMap;
}

QString ItemMetadataClipboard::formattedText() const
{
    if (!d->hasData || d->tagsMap.isEmpty())
    {
        return QString();
    }

    QStringList lines;
    lines << i18n("--- digiKam Metadata ---");

    for (auto it = d->tagsMap.constBegin(); it != d->tagsMap.constEnd(); ++it)
    {
        const QString& tagKey         = it.key();
        const QStringList& tagDetails = it.value();
        QString tagVal                = tagDetails.value(2);

        lines << QString::fromLatin1("%1: %2").arg(tagKey, tagVal);
    }

    return lines.join(QLatin1Char('\n'));
}

QStringList ItemMetadataClipboard::defaultWhiteList()
{
    // Full validated whitelist of descriptive and attribution tags
    // based on digiKam MetadataEdit plugin specifications

    return QStringList()

        // --- EXIF (Descriptive, Attribution, Timestamps, and GPS) ---

        << QLatin1String("Exif.Image.DocumentName")
        << QLatin1String("Exif.Image.ImageDescription")
        << QLatin1String("Exif.Image.Artist")
        << QLatin1String("Exif.Image.Copyright")
        << QLatin1String("Exif.Photo.UserComment")
        << QLatin1String("Exif.Photo.DateTimeOriginal")
        << QLatin1String("Exif.Photo.SubSecTimeOriginal")
        << QLatin1String("Exif.Photo.DateTimeDigitized")
        << QLatin1String("Exif.Photo.SubSecTimeDigitized")
        << QLatin1String("Exif.GPSInfo.GPSLatitude")
        << QLatin1String("Exif.GPSInfo.GPSLatitudeRef")
        << QLatin1String("Exif.GPSInfo.GPSLongitude")
        << QLatin1String("Exif.GPSInfo.GPSLongitudeRef")
        << QLatin1String("Exif.GPSInfo.GPSAltitude")
        << QLatin1String("Exif.GPSInfo.GPSAltitudeRef")

        // --- IPTC (Content, Credits, Identification, Dates, Location, Keywords) ---

        << QLatin1String("Iptc.Application2.Caption")
        << QLatin1String("Iptc.Application2.Headline")
        << QLatin1String("Iptc.Application2.Writer")
        << QLatin1String("Iptc.Application2.Byline")
        << QLatin1String("Iptc.Application2.BylineTitle")
        << QLatin1String("Iptc.Application2.Credit")
        << QLatin1String("Iptc.Application2.Source")
        << QLatin1String("Iptc.Application2.Contact")
        << QLatin1String("Iptc.Application2.Copyright")
        << QLatin1String("Iptc.Application2.ObjectName")
        << QLatin1String("Iptc.Application2.SpecialInstructions")
        << QLatin1String("Iptc.Application2.DateCreated")
        << QLatin1String("Iptc.Application2.TimeCreated")
        << QLatin1String("Iptc.Application2.City")
        << QLatin1String("Iptc.Application2.ProvinceState")
        << QLatin1String("Iptc.Application2.SubLocation")
        << QLatin1String("Iptc.Application2.CountryName")
        << QLatin1String("Iptc.Application2.CountryCode")
        << QLatin1String("Iptc.Application2.LocationName")
        << QLatin1String("Iptc.Application2.LocationCode")
        << QLatin1String("Iptc.Application2.Keywords")

        // --- XMP (Mirrors of EXIF & IPTC: Content, Credits, Dates, Location, Categories) ---

        << QLatin1String("Xmp.dc.title")
        << QLatin1String("Xmp.dc.description")
        << QLatin1String("Xmp.dc.rights")
        << QLatin1String("Xmp.xmpRights.UsageTerms")
        << QLatin1String("Xmp.photoshop.Headline")
        << QLatin1String("Xmp.photoshop.CaptionWriter")
        << QLatin1String("Xmp.dc.creator")
        << QLatin1String("Xmp.photoshop.AuthorsPosition")
        << QLatin1String("Xmp.photoshop.Credit")
        << QLatin1String("Xmp.photoshop.Source")
        << QLatin1String("Xmp.dc.source")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiAdrCity")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiAdrCtry")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiAdrExtadr")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiAdrPcode")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiAdrRegion")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiEmailWork")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiTelWork")
        << QLatin1String("Xmp.iptc.CreatorContactInfo/Iptc4xmpCore:CiUrlWork")
        << QLatin1String("Xmp.dc.subject")
        << QLatin1String("Xmp.photoshop.DateCreated")
        << QLatin1String("Xmp.exif.DateTimeOriginal")
        << QLatin1String("Xmp.exif.DateTimeDigitized")
        << QLatin1String("Xmp.photoshop.City")
        << QLatin1String("Xmp.photoshop.State")
        << QLatin1String("Xmp.photoshop.Country")
        << QLatin1String("Xmp.iptc.Location")
        << QLatin1String("Xmp.iptc.CountryCode")
        << QLatin1String("Xmp.iptc.IntellectualGenre")
        << QLatin1String("Xmp.photoshop.Category")
        << QLatin1String("Xmp.photoshop.SupplementalCategories")
        << QLatin1String("Xmp.iptc.Scene")
        << QLatin1String("Xmp.iptc.SubjectCode");
}

QStringList ItemMetadataClipboard::blackList()
{
    // Dangerous physical, hardware, envelope, or lifecycle tags that must never be copied

    return QStringList()

        // Camera make and model

        << QLatin1String("Exif.Image.Make")
        << QLatin1String("Exif.Image.Model")

        // Dimensions, resolution, geometry

        << QLatin1String("Exif.Image.ImageWidth")
        << QLatin1String("Exif.Image.ImageLength")
        << QLatin1String("Exif.Photo.PixelXDimension")
        << QLatin1String("Exif.Photo.PixelYDimension")
        << QLatin1String("Exif.Image.Orientation")
        << QLatin1String("Exif.Image.XResolution")
        << QLatin1String("Exif.Image.YResolution")
        << QLatin1String("Exif.Image.ResolutionUnit")

        // Hardware exposure, lens, and shooting conditions

        << QLatin1String("Exif.Photo.FNumber")
        << QLatin1String("Exif.Photo.FocalLength")
        << QLatin1String("Exif.Photo.ISOSpeedRatings")
        << QLatin1String("Exif.Photo.ExposureTime")
        << QLatin1String("Exif.Photo.Flash")
        << QLatin1String("Exif.Photo.WhiteBalance")
        << QLatin1String("Exif.Photo.ExposureProgram")
        << QLatin1String("Exif.Photo.MeteringMode")

        // File change timestamp (must never be copied between items)

        << QLatin1String("Exif.Image.DateTime")
        << QLatin1String("Xmp.tiff.DateTime")

        // Character set and envelope transmission workflow

        << QLatin1String("Iptc.Envelope.CharacterSet")
        << QLatin1String("Iptc.Envelope.ModelVersion")
        << QLatin1String("Iptc.Envelope.Destination")
        << QLatin1String("Iptc.Envelope.FileFormat")
        << QLatin1String("Iptc.Envelope.FileVersion")
        << QLatin1String("Iptc.Application2.Urgency")
        << QLatin1String("Iptc.Application2.EditStatus")
        << QLatin1String("Iptc.Application2.FixtureId")
        << QLatin1String("Iptc.Application2.ReleaseDate")
        << QLatin1String("Iptc.Application2.ReleaseTime")
        << QLatin1String("Iptc.Application2.DigitizationDate")
        << QLatin1String("Iptc.Application2.DigitizationTime")
        << QLatin1String("Xmp.photoshop.Urgency")
        << QLatin1String("Xmp.photoshop.TransmissionReference")

        // Engine-managed lifecycles

        << QLatin1String("Xmp.xmp.ModifyDate")
        << QLatin1String("Xmp.xmp.CreateDate")
        << QLatin1String("Xmp.xmp.MetadataDate");
}

bool ItemMetadataClipboard::isTagAllowed(const QString& exiv2Key)
{
    // 1. Strictly forbid Exif makernotes across camera models

    if (
        exiv2Key.startsWith(QLatin1String("Exif.MakerNote.")) ||
        exiv2Key.startsWith(QLatin1String("Exif.Canon."))     ||
        exiv2Key.startsWith(QLatin1String("Exif.Nikon."))     ||
        exiv2Key.startsWith(QLatin1String("Exif.Sony."))      ||
        exiv2Key.startsWith(QLatin1String("Exif.Olympus."))   ||
        exiv2Key.startsWith(QLatin1String("Exif.Panasonic.")) ||
        exiv2Key.startsWith(QLatin1String("Exif.Fujifilm."))
       )
    {
        return false;
    }

    // 2. Reject video/audio specific tags

    if (exiv2Key.startsWith(QLatin1String("Xmp.video.")))
    {
        return false;
    }

    // 3. Reject explicit blacklist

    if (blackList().contains(exiv2Key))
    {
        return false;
    }

    // 4. Must be part of approved whitelist (the whitelist is the sole authority)

    return defaultWhiteList().contains(exiv2Key);
}

void ItemMetadataClipboard::copy(const DMetadata& meta)
{
    clear();

    d->sourceData = meta.data();

    // Populate filtered TagsMap matching the whitelist for the selector widget

    const QStringList whiteList = defaultWhiteList();

    for (const QString& tagKey : whiteList)
    {
        if (!isTagAllowed(tagKey))
        {
            continue;
        }

        QString tagVal;

        if      (tagKey.startsWith(QLatin1String("Exif.")))
        {
            tagVal = meta.getExifTagString(tagKey.toLatin1().constData());
        }
        else if (tagKey.startsWith(QLatin1String("Iptc.")))
        {
            tagVal = meta.getIptcTagString(tagKey.toLatin1().constData());
        }
        else if (tagKey.startsWith(QLatin1String("Xmp.")))
        {
            tagVal = meta.getXmpTagString(tagKey.toLatin1().constData());
        }

        if (!tagVal.isEmpty())
        {
            QString tagTitle = tagKey.section(QLatin1Char('.'), -1, -1);
            QString tagDesc  = tagVal;
            QString tagType  = QLatin1String("String");

            d->tagsMap.insert(tagKey, QStringList() << tagTitle << tagType << tagDesc);
        }
    }

    d->hasData = !d->tagsMap.isEmpty();

    if (qobject_cast<QGuiApplication*>(qApp))
    {
        QClipboard* const clipboard = QGuiApplication::clipboard();

        if (clipboard)
        {
            const QMimeData* const currentMime = clipboard->mimeData(QClipboard::Clipboard);
            QMimeData* const mimeData          = new QMimeData();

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

            const QString text = formattedText();

            if (!text.isEmpty())
            {
                mimeData->setText(text);
            }

            clipboard->setMimeData(mimeData, QClipboard::Clipboard);
        }
    }

    qCDebug(DIGIKAM_GENERAL_LOG) << "ItemMetadataClipboard: copied"
                                 << d->tagsMap.count() << "tags";

    Q_EMIT signalClipboardChanged(d->hasData);
}

void ItemMetadataClipboard::copy(const QString& filePath)
{
    clear();

    if (filePath.isEmpty() || !QFile::exists(filePath))
    {
        return;
    }

    d->sourceFilePath = filePath;

    DMetadata meta;

    if (!meta.load(d->sourceFilePath))
    {
        qCWarning(DIGIKAM_GENERAL_LOG) << "ItemMetadataClipboard: Failed to load metadata from"
                                       << d->sourceFilePath;
        return;
    }

    copy(meta);
    d->sourceFilePath = filePath;
}

void ItemMetadataClipboard::copy(const ItemInfo& info)
{
    if (info.isNull())
    {
        clear();
        return;
    }

    copy(info.filePath());
}

void ItemMetadataClipboard::paste(const QList<ItemInfo>& targets, QWidget* const parent)
{
    if (!hasData() || targets.isEmpty())
    {
        return;
    }

    ItemMetadataPasteDialog dlg(parent);
    dlg.setAvailableTags(d->tagsMap);

    if (dlg.exec() != QDialog::Accepted)
    {
        return;
    }

    const QStringList selectedTags = dlg.selectedTags();

    if (selectedTags.isEmpty())
    {
        return;
    }

    applyMetadata(targets, selectedTags);
}

bool ItemMetadataClipboard::applyMetadata(DMetadata& targetMeta, const QStringList& selectedTags)
{
    if (!d->hasData || selectedTags.isEmpty())
    {
        return false;
    }

    // Prepare source metadata

    DMetadata srcMeta;
    srcMeta.setData(d->sourceData);

    // Identify which high-level helper groups are selected

    const bool hasAuthorOrCopyright = selectedTags.contains(QLatin1String("Exif.Image.Artist"))             ||
                                      selectedTags.contains(QLatin1String("Exif.Image.Copyright"))          ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.Byline"))      ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.BylineTitle")) ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.Credit"))      ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.Source"))      ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.Copyright"))   ||
                                      selectedTags.contains(QLatin1String("Xmp.dc.creator"))                ||
                                      selectedTags.contains(QLatin1String("Xmp.dc.rights"))                 ||
                                      selectedTags.contains(QLatin1String("Xmp.photoshop.Credit"))          ||
                                      selectedTags.contains(QLatin1String("Xmp.photoshop.Source"));

    const bool hasContactInfo       = selectedTags.contains(QLatin1String("Iptc.Application2.Contact")) ||
                                      (selectedTags.filter(QLatin1String("CreatorContactInfo")).count() > 0);

    const bool hasTitles            = selectedTags.contains(QLatin1String("Iptc.Application2.ObjectName")) ||
                                      selectedTags.contains(QLatin1String("Xmp.dc.title"));

    const bool hasComments          = selectedTags.contains(QLatin1String("Exif.Image.ImageDescription")) ||
                                      selectedTags.contains(QLatin1String("Exif.Photo.UserComment"))      ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.Caption"))   ||
                                      selectedTags.contains(QLatin1String("Xmp.dc.description"));

    const bool hasTags              = selectedTags.contains(QLatin1String("Iptc.Application2.Keywords")) ||
                                      selectedTags.contains(QLatin1String("Xmp.dc.subject"));

    const bool hasDates             = selectedTags.contains(QLatin1String("Exif.Photo.DateTimeOriginal"))   ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.DateCreated")) ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.TimeCreated")) ||
                                      selectedTags.contains(QLatin1String("Xmp.photoshop.DateCreated"))     ||
                                      selectedTags.contains(QLatin1String("Xmp.exif.DateTimeOriginal"));

    const bool hasGPS               = selectedTags.contains(QLatin1String("Exif.GPSInfo.GPSLatitude"))  ||
                                      selectedTags.contains(QLatin1String("Exif.GPSInfo.GPSLongitude")) ||
                                      selectedTags.contains(QLatin1String("Exif.GPSInfo.GPSAltitude"));

    const bool hasLocation          = selectedTags.contains(QLatin1String("Iptc.Application2.City"))          ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.ProvinceState")) ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.CountryName"))   ||
                                      selectedTags.contains(QLatin1String("Iptc.Application2.CountryCode"))   ||
                                      selectedTags.contains(QLatin1String("Xmp.photoshop.City"))              ||
                                      selectedTags.contains(QLatin1String("Xmp.photoshop.State"))             ||
                                      selectedTags.contains(QLatin1String("Xmp.photoshop.Country"))           ||
                                      selectedTags.contains(QLatin1String("Xmp.iptc.Location"));

    // Apply high-level synchronization helpers (ensuring multi-container coherence)

    if (hasAuthorOrCopyright)
    {
        Template metaTemplate = srcMeta.getMetadataTemplate();

        if (!metaTemplate.isEmpty())
        {
            targetMeta.setMetadataTemplate(metaTemplate);
        }
    }

    if (hasContactInfo)
    {
        IptcCoreContactInfo contactInfo = srcMeta.getCreatorContactInfo();

        if (!contactInfo.isNull())
        {
            targetMeta.setCreatorContactInfo(contactInfo);
        }
    }

    if (hasTitles)
    {
        CaptionsMap titlesMap = srcMeta.getItemTitles();

        if (!titlesMap.isEmpty())
        {
            targetMeta.setItemTitles(titlesMap);
        }
    }

    if (hasComments)
    {
        CaptionsMap commentsMap = srcMeta.getItemComments();

        if (!commentsMap.isEmpty())
        {
            targetMeta.setItemComments(commentsMap);
        }
    }

    if (hasTags)
    {
        QStringList tagsPath;

        if (srcMeta.getItemTagsPath(tagsPath) && !tagsPath.isEmpty())
        {
            targetMeta.setItemTagsPath(tagsPath);
        }
    }

    if (hasDates)
    {
        QDateTime itemDateTime = srcMeta.getItemDateTime();

        if (itemDateTime.isValid())
        {
            targetMeta.setImageDateTime(itemDateTime, false);
        }
    }

    if (hasGPS)
    {
        double gpsAlt = 0.0;
        double gpsLat = 0.0;
        double gpsLon = 0.0;

        if (srcMeta.getGPSInfo(gpsAlt, gpsLat, gpsLon))
        {
            targetMeta.setGPSInfo(gpsAlt, gpsLat, gpsLon);
        }
    }

    if (hasLocation)
    {
        IptcCoreLocationInfo locationInfo = srcMeta.getIptcCoreLocation();

        if (!locationInfo.isNull())
        {
            targetMeta.setIptcCoreLocation(locationInfo);
        }
    }

    // Determine target format capabilities if file path is available and exists on disk

    bool canWriteExif  = true;
    bool canWriteIptc  = true;
    bool canWriteXmp   = true;
    QString targetPath = targetMeta.getFilePath();

    if (!targetPath.isEmpty() && QFile::exists(targetPath))
    {
        canWriteExif = DMetadata::canWriteExif(targetPath);
        canWriteIptc = DMetadata::canWriteIptc(targetPath);
        canWriteXmp  = DMetadata::canWriteXmp(targetPath);
    }

    // Typed access for remaining fine-grained individual tags

    for (const QString& tagKey : selectedTags)
    {
        if (!isTagAllowed(tagKey))
        {
            continue;
        }

        if      (tagKey.startsWith(QLatin1String("Exif.")) && canWriteExif)
        {
            if (tagKey.startsWith(QLatin1String("Exif.GPSInfo.")))
            {
                continue;
            }

            QVariant var = srcMeta.getExifTagVariant(tagKey.toLatin1().constData());

            if (var.isValid())
            {
                targetMeta.setExifTagVariant(tagKey.toLatin1().constData(), var);
            }
            else
            {
                QString val = srcMeta.getExifTagString(tagKey.toLatin1().constData());

                if (!val.isEmpty())
                {
                    targetMeta.setExifTagString(tagKey.toLatin1().constData(), val);
                }
            }
        }
        else if (tagKey.startsWith(QLatin1String("Iptc.")) && canWriteIptc)
        {
            QString val = srcMeta.getIptcTagString(tagKey.toLatin1().constData());

            if (!val.isEmpty())
            {
                targetMeta.setIptcTagString(tagKey.toLatin1().constData(), val);
            }
        }
        else if (tagKey.startsWith(QLatin1String("Xmp.")) && canWriteXmp)
        {
            // Check LangAlt, Seq, Bag, or regular string

            QString alt = srcMeta.getXmpTagStringLangAlt(tagKey.toLatin1().constData(), QLatin1String("x-default"), true);

            if (!alt.isEmpty())
            {
                targetMeta.setXmpTagStringLangAlt(tagKey.toLatin1().constData(), alt, QLatin1String("x-default"));
            }
            else
            {
                QStringList seq = srcMeta.getXmpTagStringSeq(tagKey.toLatin1().constData());

                if (!seq.isEmpty())
                {
                    targetMeta.setXmpTagStringSeq(tagKey.toLatin1().constData(), seq);
                }
                else
                {
                    QStringList bag = srcMeta.getXmpTagStringBag(tagKey.toLatin1().constData(), true);

                    if (!bag.isEmpty())
                    {
                        targetMeta.setXmpTagStringBag(tagKey.toLatin1().constData(), bag);
                    }
                    else
                    {
                        QString val = srcMeta.getXmpTagString(tagKey.toLatin1().constData());

                        if (!val.isEmpty())
                        {
                            targetMeta.setXmpTagString(tagKey.toLatin1().constData(), val);
                        }
                    }
                }
            }
        }
    }

    return true;
}

void ItemMetadataClipboard::applyMetadata(const QStringList& targetFilePaths, const QStringList& selectedTags)
{
    if (targetFilePaths.isEmpty() || selectedTags.isEmpty() || !d->hasData)
    {
        return;
    }

    QMimeDatabase mimeDB;

    for (const QString& filePath : targetFilePaths)
    {
        QString mimeType = mimeDB.mimeTypeForFile(filePath).name();

        if (
            mimeType.startsWith(QLatin1String("video/")) ||
            mimeType.startsWith(QLatin1String("audio/")) ||
            !DMetadata::supportMetadataWriting(mimeType)
           )
        {
            qCDebug(DIGIKAM_GENERAL_LOG) << "Skipping unsupported file type:" << mimeType << filePath;

            continue;
        }

        DMetadata targetMeta;

        if (!targetMeta.load(filePath))
        {
            qCWarning(DIGIKAM_GENERAL_LOG) << "Failed to load target metadata for" << filePath;

            continue;
        }

        if (applyMetadata(targetMeta, selectedTags))
        {
            if (targetMeta.applyChanges())
            {
                ItemAttributesWatch::instance()->fileMetadataChanged(QUrl::fromLocalFile(filePath));
            }
            else
            {
                qCWarning(DIGIKAM_GENERAL_LOG) << "Failed to apply metadata changes to" << filePath;
            }
        }
    }
}

void ItemMetadataClipboard::applyMetadata(const QList<ItemInfo>& targets, const QStringList& selectedTags)
{
    if (targets.isEmpty() || selectedTags.isEmpty() || !d->hasData)
    {
        return;
    }

    const bool hasGPS = selectedTags.contains(QLatin1String("Exif.GPSInfo.GPSLatitude"))  ||
                        selectedTags.contains(QLatin1String("Exif.GPSInfo.GPSLongitude")) ||
                        selectedTags.contains(QLatin1String("Exif.GPSInfo.GPSAltitude"));

    double gpsAlt     = 0.0;
    double gpsLat     = 0.0;
    double gpsLon     = 0.0;
    bool hasValidGps  = false;

    if (hasGPS)
    {
        DMetadata srcMeta;
        srcMeta.setData(d->sourceData);
        hasValidGps = srcMeta.getGPSInfo(gpsAlt, gpsLat, gpsLon);
    }

    // Set up progress tracking and task splitting for responsive batch execution

    FileActionProgress* const progress = new FileActionProgress(QLatin1String("ItemMetadataClipboardProgress"));
    progress->setLabel(i18n("Pasting metadata"));

    FileActionItemInfoList taskList    = FileActionItemInfoList::create(targets);
    int totalCount                     = targets.count();
    int processedCount                 = 0;

    for (ItemInfoTaskSplitter splitter(taskList); splitter.hasNext();)
    {
        FileActionItemInfoList chunk = splitter.next();

        for (const ItemInfo& info : std::as_const(chunk))
        {
            QString filePath = info.filePath();
            QMimeDatabase mimeDB;
            QString mimeType = mimeDB.mimeTypeForFile(filePath).name();

            // Capability Check 1: Exclude unsupported formats (e.g. video/audio files)

            if (
                mimeType.startsWith(QLatin1String("video/")) ||
                mimeType.startsWith(QLatin1String("audio/")) ||
                !DMetadata::supportMetadataWriting(mimeType)
               )
            {
                qCDebug(DIGIKAM_GENERAL_LOG) << "Skipping unsupported file type:" << mimeType << filePath;
                processedCount++;
                progress->setProgress((unsigned int)(((float)processedCount / (float)totalCount) * 100));

                continue;
            }

            DMetadata targetMeta;

            if (!targetMeta.load(filePath))
            {
                qCWarning(DIGIKAM_GENERAL_LOG) << "Failed to load target metadata for" << filePath;
                processedCount++;
                progress->setProgress((unsigned int)(((float)processedCount / (float)totalCount) * 100));

                continue;
            }

            if (applyMetadata(targetMeta, selectedTags))
            {
                if (hasGPS && hasValidGps && (info.id() > 0))
                {
                    // Refresh geolocation in digiKam database

                    ItemPosition pos = info.imagePosition();
                    pos.setLatitude(gpsLat);
                    pos.setLongitude(gpsLon);
                    pos.setAltitude(gpsAlt);
                    pos.apply();
                }

                // Persist changes honoring MetaEngineSettings (sidecar creation, lazy sync, etc.)

                if (targetMeta.applyChanges())
                {
                    ItemAttributesWatch::instance()->fileMetadataChanged(QUrl::fromLocalFile(filePath));
                }
                else
                {
                    qCWarning(DIGIKAM_GENERAL_LOG) << "Failed to apply metadata changes to" << filePath;
                }
            }

            processedCount++;
            progress->setProgress((unsigned int)(((float)processedCount / (float)totalCount) * 100));
            progress->setStatus(info.name());
        }
    }

    progress->setComplete();

    qCDebug(DIGIKAM_GENERAL_LOG) << "ItemMetadataClipboard: successfully processed"
                                 << processedCount << "targets";
}

} // namespace Digikam
