/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2003-01-21
 * Description : Gphoto2 camera interface
 *
 * SPDX-FileCopyrightText: 2003-2005 by Renchi Raju <renchi dot raju at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2012 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "gpcamera_p.h"

namespace Digikam
{

bool GPCamera::getFolders(const QString& folder)
{

#ifdef HAVE_GPHOTO2

    int         errorCode;
    CameraList* clist = nullptr;
    gp_list_new(&clist);

    d->status->cancel = false;
    errorCode         = gp_camera_folder_list_folders(d->camera, QFile::encodeName(folder).constData(), clist, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get folders list from camera!";
        printGphotoErrorDescription(errorCode);
        gp_list_unref(clist);

        return false;
    }

    QStringList subFolderList;
    int count = gp_list_count(clist);

    if (count < 1)
    {
        return true;
    }

    for (int i = 0 ; i < count ; ++i)
    {
        const char* subFolder = nullptr;
        errorCode             = gp_list_get_name(clist, i, &subFolder);

        if (errorCode != GP_OK)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get folder name from camera!";
            printGphotoErrorDescription(errorCode);
            gp_list_unref(clist);

            return false;
        }

        subFolderList.append(folder + QFile::decodeName(subFolder) + QLatin1Char('/'));
    }

    gp_list_unref(clist);

    Q_EMIT signalFolderList(subFolderList);

    return true;

#else

    Q_UNUSED(folder);
    return false;

#endif // HAVE_GPHOTO2

}

// TODO unused, remove?

bool GPCamera::getItemsList(const QString& folder, QStringList& itemsList)
{

#ifdef HAVE_GPHOTO2

    int         errorCode;
    CameraList* clist = nullptr;
    const char* cname = nullptr;

    gp_list_new(&clist);

    d->status->cancel = false;
    errorCode         = gp_camera_folder_list_files(d->camera, QFile::encodeName(folder).constData(), clist, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get folder files list from camera!";
        printGphotoErrorDescription(errorCode);
        gp_list_unref(clist);

        return false;
    }

    int count = gp_list_count(clist);

    for (int i = 0 ; i < count ; ++i)
    {
        errorCode = gp_list_get_name(clist, i, &cname);

        if (errorCode != GP_OK)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get file name from camera!";
            printGphotoErrorDescription(errorCode);
            gp_list_unref(clist);

            return false;
        }

        itemsList.append(QFile::decodeName(cname));
    }

    gp_list_unref(clist);

    return true;

#else

    Q_UNUSED(folder);
    Q_UNUSED(itemsList);

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::getItemsInfoList(const QString& folder, bool useMetadata, CamItemInfoList& items)
{

#ifdef HAVE_GPHOTO2

    int         errorCode;
    CameraList* clist = nullptr;
    const char* cname = nullptr;

    gp_list_new(&clist);

    d->status->cancel = false;
    errorCode         = gp_camera_folder_list_files(d->camera, QFile::encodeName(folder).constData(), clist, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get folder files list from camera!";
        printGphotoErrorDescription(errorCode);
        gp_list_unref(clist);

        return false;
    }

    int count = gp_list_count(clist);

    for (int i = 0 ; i < count ; ++i)
    {
        errorCode = gp_list_get_name(clist, i, &cname);

        if (errorCode != GP_OK)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get file name from camera!";
            printGphotoErrorDescription(errorCode);
            gp_list_unref(clist);

            return false;
        }

        // TODO: for further speed-up, getItemInfoInternal call could be called separately when needed

        CamItemInfo info;
        getItemInfoInternal(folder, QFile::decodeName(cname), info, useMetadata);
        items.append(info);
    }

    gp_list_unref(clist);

    return true;

#else

    Q_UNUSED(folder);
    Q_UNUSED(useMetadata);
    Q_UNUSED(items);

    return false;

#endif // HAVE_GPHOTO2

}

void GPCamera::getItemInfo(const QString& folder, const QString& itemName, CamItemInfo& info, bool useMetadata)
{

#ifdef HAVE_GPHOTO2

    getItemInfoInternal(folder, itemName, info, useMetadata);

#else
    Q_UNUSED(folder);
    Q_UNUSED(itemName);
    Q_UNUSED(info);
    Q_UNUSED(useMetadata);

#endif // HAVE_GPHOTO2

}

void GPCamera::getItemInfoInternal(const QString& folder, const QString& itemName, CamItemInfo& info, bool useMetadata)
{

#ifdef HAVE_GPHOTO2

    info.folder          = folder;
    info.name            = itemName;
    d->status->cancel    = false;
    info.previewPossible = false;

    CameraFileInfo cfinfo;
    gp_camera_file_get_info(d->camera, QFile::encodeName(info.folder).constData(),
                            QFile::encodeName(info.name).constData(), &cfinfo, d->status->context);

    // if preview has size field, it's a valid preview most likely, otherwise we'll skip it later on

    if (cfinfo.preview.fields & GP_FILE_INFO_SIZE)
    {
        info.previewPossible = true;
    }

    if (cfinfo.file.fields & GP_FILE_INFO_STATUS)
    {
        if (cfinfo.file.status == GP_FILE_STATUS_DOWNLOADED)
        {
            info.downloaded = CamItemInfo::DownloadedYes;
        }
    }

    if (cfinfo.file.fields & GP_FILE_INFO_SIZE)
    {
        info.size = cfinfo.file.size;
    }

    if (cfinfo.file.fields & GP_FILE_INFO_PERMISSIONS)
    {
        if (cfinfo.file.permissions & GP_FILE_PERM_READ)
        {
            info.readPermissions = 1;
        }
        else
        {
            info.readPermissions = 0;
        }

        if (cfinfo.file.permissions & GP_FILE_PERM_DELETE)
        {
            info.writePermissions = 1;
        }
        else
        {
            info.writePermissions = 0;
        }
    }

/*
        The mime type returned by Gphoto2 is dummy with all RAW files.

        if (cfinfo.file.fields & GP_FILE_INFO_TYPE)
        {
            info.mime = cfinfo.file.type;
        }
*/

    info.mime = mimeType(info.name.section(QLatin1Char('.'), -1).toLower());

    if (!info.mime.isEmpty())
    {
        if (useMetadata)
        {
            // Try to use file metadata

            QScopedPointer<DMetadata> meta(new DMetadata);
            getMetadata(folder, itemName, *meta);
            fillItemInfoFromMetadata(info, *meta);

            // Fall back to camera file system info

            if (info.ctime.isNull())
            {
                if (cfinfo.file.fields & GP_FILE_INFO_MTIME)
                {
                    info.ctime = asDateTimeUTC(QDateTime::fromSecsSinceEpoch(cfinfo.file.mtime));
                }
                else
                {
                    info.ctime = asDateTimeUTC(QDateTime::currentDateTime());
                }
            }
        }
        else
        {
            // Only use properties provided by camera.

            if (cfinfo.file.fields & GP_FILE_INFO_MTIME)
            {
                info.ctime = asDateTimeUTC(QDateTime::fromSecsSinceEpoch(cfinfo.file.mtime));
            }
            else
            {
                info.ctime = asDateTimeUTC(QDateTime::currentDateTime());
            }

            if (cfinfo.file.fields & GP_FILE_INFO_WIDTH)
            {
                info.width = cfinfo.file.width;
            }

            if (cfinfo.file.fields & GP_FILE_INFO_HEIGHT)
            {
                info.height = cfinfo.file.height;
            }
        }
    }

#else

    Q_UNUSED(folder);
    Q_UNUSED(itemName);
    Q_UNUSED(info);
    Q_UNUSED(useMetadata);

#endif // HAVE_GPHOTO2

}

bool GPCamera::getThumbnail(const QString& folder, const QString& itemName, QImage& thumbnail)
{

#ifdef HAVE_GPHOTO2

    int                errorCode;
    CameraFile*        cfile = nullptr;
    const char*        data  = nullptr;
    unsigned long int  size;

    gp_file_new(&cfile);

    d->status->cancel = false;
    errorCode         = gp_camera_file_get(d->camera, QFile::encodeName(folder).constData(),
                                           QFile::encodeName(itemName).constData(),
                                           GP_FILE_TYPE_PREVIEW,
                                           cfile, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get camera item!" << folder << itemName;
        printGphotoErrorDescription(errorCode);
        gp_file_unref(cfile);

        return false;
    }

    errorCode = gp_file_get_data_and_size(cfile, &data, &size);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get thumbnail from camera item!" << folder << itemName;
        printGphotoErrorDescription(errorCode);
        gp_file_unref(cfile);

        return false;
    }

    thumbnail.loadFromData(reinterpret_cast<const unsigned char*>(data), (uint) size);

    gp_file_unref(cfile);

    return !thumbnail.isNull();

#else

    Q_UNUSED(folder);
    Q_UNUSED(itemName);
    Q_UNUSED(thumbnail);

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::getMetadata(const QString& folder, const QString& itemName, DMetadata& meta)
{

#ifdef HAVE_GPHOTO2

    int               errorCode;
    CameraFile*       cfile = nullptr;
    const char*       data  = nullptr;
    unsigned long int size;

    gp_file_new(&cfile);

    d->status->cancel = false;
    errorCode         = gp_camera_file_get(d->camera, QFile::encodeName(folder).constData(),
                                           QFile::encodeName(itemName).constData(),
                                           GP_FILE_TYPE_EXIF,
                                           cfile, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get camera item!";
        printGphotoErrorDescription(errorCode);
        gp_file_unref(cfile);

        return false;
    }

    errorCode = gp_file_get_data_and_size(cfile, &data, &size);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get Exif data from camera item!";
        printGphotoErrorDescription(errorCode);
        gp_file_unref(cfile);

        return false;
    }

    QByteArray exifData(data, size);

    gp_file_unref(cfile);

    // Sometimes, GPhoto2 drivers return complete APP1 JFIF section. Exiv2 cannot
    // decode (yet) exif metadata from APP1. We will find Exif header to get data at this place
    // to please with Exiv2...

    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Size of Exif metadata from camera = " << exifData.size();

    if (!exifData.isEmpty())
    {
        char exifHeader[] = { 0x45, 0x78, 0x69, 0x66, 0x00, 0x00 };
        int i             = exifData.indexOf(*exifHeader);

        if (i != -1)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Exif header found at position " << i;
            i = i + sizeof(exifHeader);
            QByteArray ba;
            ba.resize(exifData.size() - i);
            memcpy(ba.data(), exifData.data() + i, ba.size());
            meta.setExif(ba);

            return true;
        }
    }

    return false;

#else

    Q_UNUSED(folder);
    Q_UNUSED(itemName);
    Q_UNUSED(meta);

    return false;

#endif // HAVE_GPHOTO2

}

} // namespace Digikam
