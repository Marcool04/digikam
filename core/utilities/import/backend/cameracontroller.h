/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-09-17
 * Description : digital camera controller
 *
 * SPDX-FileCopyrightText: 2004-2005 by Renchi Raju <renchi dot raju at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2012 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QThread>
#include <QString>
#include <QFileInfo>

// Local includes

#include "downloadsettings.h"
#include "camiteminfo.h"
#include "dmetadata.h"
#include "dkcamera.h"
#include "dhistoryview.h"
#include "digikam_export.h"

namespace Digikam
{

class CameraCommand;

/**
 * The digital camera controller. This class hosts a thread processing the
 * commands sent to the camera device, such as listing, downloading, uploading,
 * locking, and deleting items.
 */
class DIGIKAM_GUI_EXPORT CameraController : public QThread
{
    Q_OBJECT

public:

    /**
     * Create the camera controller for the camera device specified by its title, model, port, and path.
     */
    explicit CameraController(QWidget* const parent,
                              const QString& title,
                              const QString& model,
                              const QString& port,
                              const QString& path);
    /**
     * Destructor. Cancel the pending commands, stop the thread, and release the camera device.
     */
    ~CameraController()                                       override;

    /**
     * Return true if the camera device provides thumbnails.
     */
    bool cameraThumbnailSupport()                       const;
    /**
     * Return true if the camera device supports items deletion.
     */
    bool cameraDeleteSupport()                          const;
    /**
     * Return true if the camera device supports items upload.
     */
    bool cameraUploadSupport()                          const;
    /**
     * Return true if the camera device supports folders creation.
     */
    bool cameraMkDirSupport()                           const;
    /**
     * Return true if the camera device supports folders removal.
     */
    bool cameraDelDirSupport()                          const;
    /**
     * Return true if the camera device supports image capture.
     */
    bool cameraCaptureImageSupport()                    const;
    /**
     * Return true if the camera device supports image capture preview.
     */
    bool cameraCaptureImagePreviewSupport()             const;

    /**
     * Return the path of the camera device.
     */
    QString cameraPath()                                const;
    /**
     * Return the title of the camera device.
     */
    QString cameraTitle()                               const;

    /**
     * Return the driver type used to handle the camera device.
     */
    DKCamera::CameraDriverType cameraDriverType()       const;

    /**
     * Return the MD5 sum identity of the camera device.
     */
    QByteArray cameraMD5ID()                            const;

    /**
     * Trigger an image capture on the camera device.
     */
    void capture();
    /**
     * List the folders and the files hosted in the camera root folder.
     */
    void listRootFolder(bool useMetadata);
    /**
     * List the folders hosted in camera, or in the sub-folder given in argument.
     */
    void listFolders(const QString& folder = QString());
    /**
     * List the files hosted in the given camera folder.
     */
    void listFiles(const QString& folder, bool useMetadata);
    /**
     * Query the free space available on the camera device.
     */
    void getFreeSpace();
    /**
     * Query the metadata of the given camera item.
     */
    void getMetadata(const QString& folder, const QString& file);
    /**
     * Query the camera information as summary, manual, and description texts.
     */
    void getCameraInformation();
    /**
     * Query a live preview image from the camera device.
     */
    void getPreview();

    /**
     * Get thumbnails for a list of camera items plus advanced information from metadata.
     */
    CameraCommand* getThumbsInfo(const CamItemInfoList& infoList, int thumbSize);
    /**
     * Move the given thumbnails command on front of the queue to prioritize it.
     */
    void moveThumbsInfo(const CameraCommand* const cmd);

    /**
     * Download the given camera item using the download settings.
     */
    void download(const DownloadSettings& downloadSettings);
    /**
     * Download the list of camera items using the download settings.
     */
    void download(const DownloadSettingsList& list);
    /**
     * Upload the local file into the camera destination folder.
     */
    void upload(const QFileInfo& srcFileInfo,
                const QString& destFile,
                const QString& destFolder);
    /**
     * Delete the given item from the camera device.
     */
    void deleteFile(const QString& folder, const QString& file);
    /**
     * Lock or unlock the given item on the camera device.
     */
    void lockFile(const QString& folder, const QString& file, bool lock);
    /**
     * Download the given camera item to a temporary file and open it with the desktop.
     */
    void openFile(const QString& folder, const QString& file);

    /**
     * Return the mime-type icon for the camera item name.
     */
    QIcon mimeTypeThumbnail(const QString& itemName)    const;

Q_SIGNALS:

    /**
     * Signal to emit the camera controller busy status.
     */
    void signalBusy(bool val);
    /**
     * Signal to emit a log message for the history view.
     */
    void signalLogMsg(const QString& msg,
                      DHistoryView::EntryType type,
                      const QString& folder,
                      const QString& file);
    /**
     * Signal to emit the camera information texts.
     */
    void signalCameraInformation(const QString& summary,
                                 const QString& manual,
                                 const QString& about);
    /**
     * Signal to emit the free space available on the camera device.
     */
    void signalFreeSpace(qint64 bytesSize,
                         qint64 bytesAvail);
    /**
     * Signal to emit the camera live preview image.
     */
    void signalPreview(const QImage& preview);

    /**
     * Signal to emit the camera connection status.
     */
    void signalConnected(bool val);
    /**
     * Signal to emit the list of folders hosted in camera.
     */
    void signalFolderList(const QStringList& folderList);
    /**
     * Signal to emit the list of items hosted in camera.
     */
    void signalFileList(const CamItemInfoList& infoList);
    /**
     * Signal to emit the item uploaded to the camera device.
     */
    void signalUploaded(const CamItemInfo& itemInfo);
    /**
     * Signal to emit the item download status.
     */
    void signalDownloaded(const QString& folder,
                          const QString& file,
                          const QString& temp,
                          int status);
    /**
     * Signal to emit the item deletion status.
     */
    void signalDeleted(const QString& folder,
                       const QString& file,
                       bool status);
    /**
     * Signal to emit the item lock status.
     */
    void signalLocked(const QString& folder,
                      const QString& file,
                      bool status);
    /**
     * Signal to emit the item thumbnail.
     */
    void signalThumbInfo(const QString& folder,
                         const QString& file,
                         const CamItemInfo& itemInfo,
                         const QImage& thumb);
    /**
     * Signal to emit a failure while downloading the item thumbnail.
     */
    void signalThumbInfoFailed(const QString& folder,
                               const QString& file,
                               const CamItemInfo& itemInfo);
    /**
     * Signal to emit the item metadata.
     */
    void signalMetadata(const QString& folder,
                        const QString& file,
                        const MetaEngineData& exifData);

    /**
     * Internal signal to relay a download failure to the GUI thread.
     */
    void signalInternalDownloadFailed(const QString& folder,
                                      const QString& file);
    /**
     * Internal signal to relay an upload failure to the GUI thread.
     */
    void signalInternalUploadFailed(const QString& folder,
                                    const QString& file,
                                    const QString& src);
    /**
     * Internal signal to relay a deletion failure to the GUI thread.
     */
    void signalInternalDeleteFailed(const QString& folder,
                                    const QString& file);
    /**
     * Internal signal to relay a lock failure to the GUI thread.
     */
    void signalInternalLockFailed(const QString& folder,
                                  const QString& file);

public Q_SLOTS:

    /**
     * Cancel all the pending camera commands and requests.
     */
    void slotCancel();
    /**
     * (Re)connect the camera device.
     */
    void slotConnect();

protected:

    /**
     * Reimplementation from QThread to process the camera commands in background.
     */
    void run()                                                    override;
    /**
     * Execute the given camera command and emit the corresponding signals.
     */
    void executeCommand(CameraCommand* const cmd);

private Q_SLOTS:

    /**
     * Handle a download failure reported by the camera backend.
     */
    void slotDownloadFailed(const QString& folder,
                            const QString& file);
    /**
     * Handle an upload failure reported by the camera backend.
     */
    void slotUploadFailed(const QString& folder,
                          const QString& file,
                          const QString& src);
    /**
     * Handle a deletion failure reported by the camera backend.
     */
    void slotDeleteFailed(const QString& folder,
                          const QString& file);
    /**
     * Handle a lock failure reported by the camera backend.
     */
    void slotLockFailed(const QString& folder,
                        const QString& file);

private:

    /**
     * Send a log message to the history view through the signalLogMsg() signal.
     */
    void sendLogMsg(const QString& msg,
                    DHistoryView::EntryType type = DHistoryView::StartingEntry,
                    const QString& folder = QString(),
                    const QString& file = QString());

    /**
     * Queue the given command for processing in the controller thread.
     */
    void addCommand(CameraCommand* const cmd);
    /**
     * Return true if all the camera commands queues are empty.
     */
    bool queueIsEmpty()                                 const;

private:

    class Private;
    Private* const d = nullptr;
};

} // namespace Digikam
