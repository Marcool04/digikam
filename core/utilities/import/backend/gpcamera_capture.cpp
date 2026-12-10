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

bool GPCamera::getFreeSpace(qint64& bytesSize, qint64& bytesAvail)
{

#ifdef HAVE_GPHOTO2

    // NOTE: This method depends of libgphoto2 2.4.0

    int                       nrofsinfos;
    CameraStorageInformation* sinfos = nullptr;

    d->status->cancel = false;
    int errorCode     = gp_camera_get_storageinfo(d->camera, &sinfos, &nrofsinfos, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Getting storage information not supported for this camera!";
        printGphotoErrorDescription(errorCode);

        return false;
    }

    for (int i = 0 ; i < nrofsinfos ; ++i)
    {
        if (sinfos[i].fields & GP_STORAGEINFO_FILESYSTEMTYPE)
        {
            switch (sinfos[i].fstype)
            {
                case GP_STORAGEINFO_FST_UNDEFINED:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage fstype: undefined";
                    break;
                }

                case GP_STORAGEINFO_FST_GENERICFLAT:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage fstype: flat, all in one directory";
                    break;
                }

                case GP_STORAGEINFO_FST_GENERICHIERARCHICAL:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage fstype: generic tree hierarchy";
                    break;
                }

                case GP_STORAGEINFO_FST_DCF:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "DCIM style storage";
                    break;
                }
            }
        }

        if (sinfos[i].fields & GP_STORAGEINFO_LABEL)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage label: " << QString::fromUtf8(sinfos[i].label);
        }

        if (sinfos[i].fields & GP_STORAGEINFO_DESCRIPTION)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage description: " << QString::fromUtf8(sinfos[i].description);
        }

        if (sinfos[i].fields & GP_STORAGEINFO_BASE)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage base-dir: " << QString::fromUtf8(sinfos[i].basedir);

            // TODO in order for this to work, the upload dialog needs to be fixed.
/*
            if (nrofsinfos == 1)
            {
                qCDebug(DIGIKAM_IMPORTUI_LOG) << "Only one storage, so setting storage directory to" << sinfos[i].basedir;
                m_path = QString(sinfos[i].basedir);
            }
*/
        }

        if (sinfos[i].fields & GP_STORAGEINFO_ACCESS)
        {
            switch (sinfos[i].access)
            {
                case GP_STORAGEINFO_AC_READWRITE:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage access: R/W";
                    break;
                }

                case GP_STORAGEINFO_AC_READONLY:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage access: RO";
                    break;
                }

                case GP_STORAGEINFO_AC_READONLY_WITH_DELETE:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage access: RO + Del";
                    break;
                }

                default:
                {
                    break;
                }
            }
        }

        if (sinfos[i].fields & GP_STORAGEINFO_STORAGETYPE)
        {
            switch (sinfos[i].type)
            {
                case GP_STORAGEINFO_ST_FIXED_ROM:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage type: fixed ROM";
                    break;
                }

                case GP_STORAGEINFO_ST_REMOVABLE_ROM:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage type: removable ROM";
                    break;
                }

                case GP_STORAGEINFO_ST_FIXED_RAM:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage type: fixed RAM";
                    break;
                }

                case GP_STORAGEINFO_ST_REMOVABLE_RAM:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage type: removable RAM";
                    break;
                }

                case GP_STORAGEINFO_ST_UNKNOWN:
                default:
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage type: unknown";
                    break;
                }
            }
        }

        if (sinfos[i].fields & GP_STORAGEINFO_MAXCAPACITY)
        {
            bytesSize += sinfos[i].capacitykbytes * 1024;
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage capacity: " << bytesSize;
        }

        if (sinfos[i].fields & GP_STORAGEINFO_FREESPACEKBYTES)
        {
            bytesAvail += sinfos[i].freekbytes * 1024;
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Storage free-space: " << bytesAvail;
        }
    }

    return true;

#else

    Q_UNUSED(bytesSize);
    Q_UNUSED(bytesAvail);

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::getPreview(QImage& preview)
{

#ifdef HAVE_GPHOTO2

    int               errorCode;
    CameraFile*       cfile = nullptr;
    const char*       data  = nullptr;
    unsigned long int size;

    d->status->cancel = false;
    gp_file_new(&cfile);

    errorCode = gp_camera_capture_preview(d->camera, cfile, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to initialize camera preview mode!";
        printGphotoErrorDescription(errorCode);
        gp_file_unref(cfile);

        return false;
    }

    errorCode = gp_file_get_data_and_size(cfile, &data, &size);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get preview from camera!";
        printGphotoErrorDescription(errorCode);
        gp_file_unref(cfile);

        return false;
    }

    preview.loadFromData(reinterpret_cast<const unsigned char*>(data), (uint)size);

    gp_file_unref(cfile);

    return true;

#else

    Q_UNUSED(preview);

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::capture(CamItemInfo& itemInfo)
{

#ifdef HAVE_GPHOTO2

    int            errorCode;
    CameraFilePath path;

    d->status->cancel = false;
    errorCode         = gp_camera_capture(d->camera, GP_CAPTURE_IMAGE, &path, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to take camera capture!";
        printGphotoErrorDescription(errorCode);

        return false;
    }

    // Get new camera item information.

    itemInfo.folder = QString::fromUtf8(path.folder);
    itemInfo.name   = QString::fromUtf8(path.name);

    CameraFileInfo info;
    errorCode       = gp_camera_file_get_info(d->camera, QFile::encodeName(itemInfo.folder).constData(),
                                              QFile::encodeName(itemInfo.name).constData(), &info,
                                              d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get camera item information!";
        printGphotoErrorDescription(errorCode);

        return false;
    }

    itemInfo.ctime            = QDateTime();
    itemInfo.mime             = QString();
    itemInfo.size             = -1;
    itemInfo.width            = -1;
    itemInfo.height           = -1;
    itemInfo.downloaded       = CamItemInfo::DownloadUnknown;
    itemInfo.readPermissions  = -1;
    itemInfo.writePermissions = -1;

/*  The mime type returned by Gphoto2 is dummy with all RAW files.

    if (info.file.fields & GP_FILE_INFO_TYPE)
        itemInfo.mime = info.file.type;
*/

    itemInfo.mime = mimeType(itemInfo.name.section(QLatin1Char('.'), -1).toLower());

    if (info.file.fields & GP_FILE_INFO_MTIME)
    {
        itemInfo.ctime = QDateTime::fromSecsSinceEpoch(info.file.mtime);
    }

    if (info.file.fields & GP_FILE_INFO_SIZE)
    {
        itemInfo.size = info.file.size;
    }

    if (info.file.fields & GP_FILE_INFO_WIDTH)
    {
        itemInfo.width = info.file.width;
    }

    if (info.file.fields & GP_FILE_INFO_HEIGHT)
    {
        itemInfo.height = info.file.height;
    }

    if (info.file.fields & GP_FILE_INFO_STATUS)
    {
        if (info.file.status == GP_FILE_STATUS_DOWNLOADED)
        {
            itemInfo.downloaded = CamItemInfo::DownloadedYes;
        }
        else
        {
            itemInfo.downloaded = CamItemInfo::DownloadedNo;
        }
    }

    if (info.file.fields & GP_FILE_INFO_PERMISSIONS)
    {
        if (info.file.permissions & GP_FILE_PERM_READ)
        {
            itemInfo.readPermissions = 1;
        }
        else
        {
            itemInfo.readPermissions = 0;
        }

        if (info.file.permissions & GP_FILE_PERM_DELETE)
        {
            itemInfo.writePermissions = 1;
        }
        else
        {
            itemInfo.writePermissions = 0;
        }
    }

    return true;

#else

    Q_UNUSED(itemInfo);

    return false;

#endif // HAVE_GPHOTO2

}

} // namespace Digikam
