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

#pragma once

// Local includes

#include "dkcamera.h"

class QImage;

namespace Digikam
{

class GPStatus;
class DMetadata;

/**
 * Gphoto2 camera Implementation of abstract type DKCamera
 */
class GPCamera : public DKCamera
{
    Q_OBJECT

public:

    /**
     * Create the GPhoto2 camera instance with the given title, model, port, and path.
     */
    explicit GPCamera(const QString& title, const QString& model,
                      const QString& port, const QString& path);
    /**
     * Destructor. Release the GPhoto2 camera handle and the status context.
     */
    ~GPCamera()                                                                                                         override;

    /**
     * Return the MD5 sum identity of the camera device.
     */
    QByteArray                 cameraMD5ID()                                                                            override;
    /**
     * Return the camera driver type used in backend.
     */
    DKCamera::CameraDriverType cameraDriverType()                                                                       override;

    /**
     * Connect to the camera device and initialize the GPhoto2 context.
     */
    bool doConnect()                                                                                                    override;

    /**
     * Cancel the GPhoto2 operation in progress on the camera device.
     */
    void cancel()                                                                                                       override;

    /**
     * Fetch the list of folders hosted in the given camera folder path.
     */
    bool getFolders(const QString& folder)                                                                              override;
    /**
     * Fetch the list of item names hosted in the given camera folder.
     */
    bool getItemsList(const QString& folder, QStringList& itemsList);
    /**
     * Fetch the list of item information hosted in the given camera folder.
     */
    bool getItemsInfoList(const QString& folder, bool useMetadata, CamItemInfoList& items)                              override;
    /**
     * Fetch the item information from camera, wrapped into the GPhoto context.
     */
    void getItemInfo(const QString& folder, const QString& itemName, CamItemInfo& info, bool useMetadata)               override;

    /**
     * Fetch the item thumbnail image from camera.
     */
    bool getThumbnail(const QString& folder, const QString& itemName, QImage& thumbnail)                                override;
    /**
     * Fetch the item metadata container from camera.
     */
    bool getMetadata(const QString& folder, const QString& itemName, DMetadata& meta)                                   override;

    /**
     * Lock or unlock the given item hosted in camera.
     */
    bool setLockItem(const QString& folder, const QString& itemName, bool lock)                                         override;

    /**
     * Download the item from camera to the given local file path.
     */
    bool downloadItem(const QString& folder, const QString& itemName, const QString& saveFile)                          override;
    /**
     * Delete the item from camera.
     */
    bool deleteItem(const QString& folder, const QString& itemName)                                                     override;

    /// recursively delete all items
    bool deleteAllItems(const QString& folder);

    /**
     * Upload the local file into the camera folder and return the item information.
     */
    bool uploadItem(const QString& folder, const QString& itemName, const QString& localFile, CamItemInfo& itemInfo)    override;

    /**
     * Fetch the camera summary text through the GPhoto2 backend.
     */
    bool cameraSummary(QString& summary)                                                                                override;
    /**
     * Fetch the camera manual text through the GPhoto2 backend.
     */
    bool cameraManual(QString& manual)                                                                                  override;
    /**
     * Fetch the camera about text through the GPhoto2 backend.
     */
    bool cameraAbout(QString& about)                                                                                    override;

    /**
     * Query the free space available on the camera storage.
     */
    bool getFreeSpace(qint64& bytesSize, qint64& bytesAvail)                                                            override;
    /**
     * Query a live preview image from the camera device.
     */
    bool getPreview(QImage& preview)                                                                                    override;
    /**
     * Capture a picture with the camera device and return the item information.
     */
    bool capture(CamItemInfo& itemInfo)                                                                                 override;

    // Public static methods shared with Setup Camera

    /**
     * Autodetect the camera devices connected to the computer and return the first one found.
     */
    static int  autoDetect(QString& model, QString& port);
    /**
     * Get the list of camera models supported by the GPhoto2 backend.
     */
    static void getSupportedCameras(int& count, QStringList& clist);
    /**
     * Get the list of ports supported by the GPhoto2 backend.
     */
    static void getSupportedPorts(QStringList& plist);
    /**
     * Get the list of ports supported by the given camera model.
     */
    static void getCameraSupportedPorts(const QString& model, QStringList& plist);
    /**
     * Find a USB camera connected to the computer using its vendor and product identifiers.
     */
    static bool findConnectedUsbCamera(int vendorId, int productId, QString& model, QString& port);

private:

    /**
     * Run getItemInfo implementation without being wrapped into GPhoto context
     */
    void getItemInfoInternal(const QString& folder, const QString& itemName, CamItemInfo& info, bool useMetadata);

    /**
     * Print the GPhoto2 error description for the given error code.
     */
    static void printGphotoErrorDescription(int errorCode);

private:

    /// @note disabled
    explicit GPCamera(QObject*) = delete;

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace Digikam
