/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-09-16
 * Description : Camera interface
 *
 * SPDX-FileCopyrightText: 2004-2005 by Renchi Raju <renchi dot raju at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2011 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2012      by Islam Wazery <wazery at ubuntu dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// Qt includes

#include <QDateTime>
#include <QString>
#include <QImage>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QMultiMap>
#include <QUrl>

// Local includes

#include "camiteminfo.h"
#include "dhistoryview.h"
#include "dmetadata.h"
#include "downloadsettings.h"
#include "importiconview.h"
#include "dxmlguiwindow.h"
#include "digikam_export.h"

/*
#include "camerahistoryupdater.h"
*/

namespace Digikam
{

class Album;
class PAlbum;
class CollectionLocation;
class CameraHistoryUpdater;
class ImportIconView;
class CameraThumbsCtrl;

/**
 * @brief The main window of the camera import tool.
 *
 * ImportUI implements the digiKam interface used to manage the contents
 * of digital cameras: download, upload, delete, lock, and rename camera
 * items, as well as the related views, side-bars, and status widgets.
 *
 * The internal state is held in a Private container (PIMPL, see
 * importui_p.h), and the implementation is split across several .cpp
 * files grouped by feature: importui.cpp (life-cycle),
 * importui_setup.cpp (GUI and settings setup),
 * importui_actions.cpp (actions), importui_view.cpp (views and side-bars),
 * importui_connections.cpp (controller and connections),
 * importui_download.cpp, importui_postprocessing.cpp,
 * importui_delete.cpp, importui_upload.cpp, importui_selection.cpp,
 * and importui_log.cpp.
 */
class DIGIKAM_GUI_EXPORT ImportUI : public DXmlGuiWindow
{
    Q_OBJECT

public:

    /**
     * @brief Constructor. Create the import tool interface for a camera.
     *
     * @param cameraTitle the human-readable title of the camera,
     *                    as defined in the camera list.
     * @param model       the camera model identifier.
     * @param port        the camera port (empty for USB Mass Storage cameras).
     * @param path        the camera mount point path for USB Mass Storage cameras.
     * @param startIndex  the starting number index used by the rename customizer.
     */
    explicit ImportUI(const QString& cameraTitle,
                      const QString& model,
                      const QString& port,
                      const QString& path,
                      int startIndex);

    /** @brief Destructor. Save the settings and clean up the GUI. */
    ~ImportUI()                                           override;

    /** @brief Return the singleton instance of the import tool interface, or null if not created. */
    static ImportUI* instance();

    /** @brief Return true if the camera controller is currently busy processing an operation. */
    bool isBusy()                                   const;

    /** @brief Return true if the window is closed or about to be closed. */
    bool isClosed()                                 const;

    /** @brief Return true if the camera device supports the deletion of items. */
    bool    cameraDeleteSupport()                   const;
    /** @brief Return true if the camera device supports the upload of items. */
    bool    cameraUploadSupport()                   const;
    /** @brief Return true if the camera device supports the creation of folders. */
    bool    cameraMkDirSupport()                    const;
    /** @brief Return true if the camera device supports the removal of folders. */
    bool    cameraDelDirSupport()                   const;
    /** @brief Return true if the camera is handled by the USB Mass Storage driver. */
    bool    cameraUseUMSDriver()                    const;
    /** @brief Return true if the camera is handled by the GPhoto driver. */
    bool    cameraUseGPhotoDriver()                 const;
    /** @brief Return the human-readable title of the camera. */
    QString cameraTitle()                           const;

    /** @brief Enable or disable the zoom plus (thumbnails size increase) action. */
    void enableZoomPlusAction(bool val);
    /** @brief Enable or disable the zoom minus (thumbnails size decrease) action. */
    void enableZoomMinusAction(bool val);

    /** @brief Return the download settings assembled from the "On the Fly" options. */
    DownloadSettings downloadSettings()             const;

    /** @brief Return the camera thumbnails controller instance. */
    CameraThumbsCtrl* getCameraThumbsCtrl()         const;

public:

    /// @note disabled
    DInfoInterface* infoIface(DPluginAction* const)       override
    {
        return nullptr;
    };

Q_SIGNALS:

    /** @brief Emitted when the dialog is finished with the last destination album used for a download. */
    void signalLastDestination(const QUrl&);
    /** @brief Emitted when the import window has been moved, to update the zoom tracker position. */
    void signalWindowHasMoved();
    /** @brief Emitted when the Escape key is pressed, to leave the preview mode. */
    void signalEscapePressed();
    /** @brief Emitted when a preview of a camera item is requested while it is downloaded. */
    void signalPreviewRequested(const CamItemInfo&, bool);
    /** @brief Emitted when the selection of camera items has changed. */
    void signalNewSelection(bool);

public Q_SLOTS:

    /** @brief Download camera items to the digiKam library, and optionally delete them from the camera.
     *
     * @param onlySelected true to download only the selected items, false to download all items.
     * @param deleteAfter  true to delete the items from the camera after a successful download.
     * @param pAlbum       the destination physical album, or null to ask the user.
     */
    void slotDownload(bool onlySelected, bool deleteAfter, Album* pAlbum = nullptr);

    /** @brief Upload a list of local files to the camera (public to be used in drag'n'drop). */
    void slotUploadItems(const QList<QUrl>&); // public to be used in drag'n'drop

protected:

    /** @brief Reimplemented to ask for confirmation when a camera operation is running. */
    void closeEvent(QCloseEvent* e)                       override;
    /** @brief Reimplemented to emit the signalWindowHasMoved() signal. */
    void moveEvent(QMoveEvent* e)                         override;

private:

    /** @brief Create all the actions of the interface and populate the XML GUI. */
    void setupActions();
    /** @brief Update the enabled state of the selection-dependent actions. */
    void updateActions();
    /** @brief Create all signals and slots connections of the interface. */
    void setupConnections();
    /** @brief Create the central view, the history view, the right side-bar, and the download settings expanders. */
    void setupUserArea();
    /** @brief Create the status bar widgets: progress bar, free-space indicators, filter combo-box, and zoom bar. */
    void setupStatusBar();
    /** @brief Create the keyboard-only navigation actions. */
    void setupAccelerators();
    /** @brief Create the camera controller, connect its signals, and start it. */
    void setupCameraController(const QString& model, const QString& port, const QString& path);

    /** @brief Restore the interface settings from the application configuration. */
    void readSettings();
    /** @brief Save the interface settings to the application configuration. */
    void saveSettings();
    /** @brief Create a target album (and any required parent albums) below a parent URL.
     *
     * @param parentURL the URL of the parent album.
     * @param sub       the (possibly multi-level) sub-album path to create.
     * @param date      the album creation date.
     * @param errMsg    the error message if the album creation failed.
     * @return true if the album (already) exists or was created successfully.
     */
    bool createAutoAlbum(const QUrl& parentURL, const QString& sub,
                         const QDate& date, QString& errMsg) const;

    /** @brief Process the window closing event, cancel a running operation if necessary.
     *  @return true if the dialog can be closed. */
    bool dialogClosed();
    /** @brief Finalize the dialog: update the camera start index and emit the last destination. */
    void finishDialog();
    /** @brief Refresh the free-space information of the camera storage. */
    void refreshFreeSpace();
    /** @brief Refresh the free-space information of the digiKam album library. */
    void refreshCollectionFreeSpace();
    /** @brief Delete camera items from the device after user confirmation. */
    void deleteItems(bool onlySelected, bool onlyDownloaded);
    /** @brief Toggle the write permissions (lock state) of a camera item. */
    void toggleLock(CamItemInfo& info);
    /** @brief Set the download status of a camera item, and manage the progress timer. */
    void setDownloaded(CamItemInfo& itemInfo, int status);
    /** @brief Compute the file sizes and estimated download sizes of the selected items. */
    void itemsSelectionSizeInfo(qint64& fSizeBytes, qint64& dSizeBytes);
    /** @brief Return a map of item counts per camera folder, used by the folder selection dialog. */
    QMap<QString, int> countItemsByFolders() const;
    /** @brief Classify an item for deletion between the removal list and the locked list. */
    void checkItem4Deletion(const CamItemInfo& info, QStringList& folders, QStringList& files,
                            CamItemInfoList& deleteList, CamItemInfoList& lockedList);

    /** @brief Return the category part ("image", "video", ...) of a MIME type string. */
    QString identifyCategoryforMime(const QString& mime);

    /** @brief Check the free space of the destination album before downloading. */
    bool checkDiskSpace(const PAlbum* const pAlbum);
    /** @brief Prepare the download settings from the camera items and start the download. */
    bool downloadCameraItems(const PAlbum* const pAlbum, bool onlySelected, bool deleteAfter);
    /** @brief Create the date and extension based sub-albums below the download URL. */
    bool createSubAlbums(QUrl& downloadUrl, const QString& suffix, const QDateTime& dateTime);
    /** @brief Create one sub-album below the download URL and adjust the URL to it. */
    bool createSubAlbum(QUrl& downloadUrl, const QString& subalbum, const QDate& date);
    /** @brief Create a date-based sub-album using the folder date format selected by the user. */
    bool createDateBasedSubAlbum(QUrl& downloadUrl, const QDateTime& dateTime);
    /** @brief Create an extension-based sub-album using the target file suffix. */
    bool createExtBasedSubAlbum(QUrl& downloadUrl, const QString& suffix, const QDate& date);
    /** @brief Rename the downloaded items, scan the new albums, and notify the user. */
    void postProcessAfterDownload();


    /** @brief Reimplemented to show or hide the camera thumbbar. */
    void showThumbBar(bool visible)                       override;
    /** @brief Reimplemented to restore or back up the right side-bar. */
    void showSideBars(bool visible)                       override;
    /** @brief Reimplemented to return the thumbbar visibility state. */
    bool thumbbarVisibility() const                       override;
    /** @brief Reimplemented to adapt the view to the customized full-screen mode. */
    void customizedFullScreenMode(bool set)               override;
    /** @brief Enable the thumbbar action depending on the current view mode. */
    void toogleShowBar();
    /** @brief Apply the sorting and grouping settings from ImportSettings to the icon view. */
    void setInitialSorting();
    /** @brief Apply the sidebar tab title style from the application settings. */
    void sidebarTabTitleStyleChanged();
    /** @brief Update the right side-bar contents with the given camera item. */
    void updateRightSideBar(const CamItemInfo& info);

private Q_SLOTS:

    /** @brief Cancel the current camera operation. */
    void slotCancelButton();

    /** @brief Show or hide the history log view, depending on the action state. */
    void slotShowLog();
    /** @brief Handle the camera connection status, and list the root folder when connected. */
    void slotConnected(bool val);
    /** @brief Handle the camera busy state and update the interface accordingly. */
    void slotBusy(bool val);
    /** @brief Add a message to the history log view and to the status bar progress text. */
    void slotLogMsg(const QString& msg, DHistoryView::EntryType type,
                    const QString& folder = QString(), const QString& file = QString());
    /** @brief Show the camera information dialog with the summary, manual, and about pages. */
    void slotInformation();
    /** @brief Show the camera capture dialog to take a picture from the camera. */
    void slotCapture();
    /** @brief Display the camera information returned by the camera controller. */
    void slotCameraInformation(const QString&, const QString&, const QString&);
    /** @brief Update the camera free-space widget with the values reported by the camera. */
    void slotCameraFreeSpaceInfo(qint64 bytesSize, qint64 bytesAvail);
    /** @brief Refresh the album library free-space widget when a collection location changes. */
    void slotCollectionLocationStatusChanged(const CollectionLocation& location, int oldStatus);
    /** @brief Scroll the icon view to the log entry clicked in the history view. */
    void slotHistoryEntryClicked(const QVariant&);

    /** @brief Handle the camera folder list by requesting the contents and sub-folders of each folder. */
    void slotFolderList(const QStringList& folderList);

    /** @brief Set the icon view thumb size, from the zoom slider or the settings. */
    void slotZoomSliderChanged(int size);
    /** @brief Update the zoom bar with the icon view zoom change. */
    void slotZoomChanged(double zoom);
    /** @brief Update the zoom bar with the icon view thumb size change. */
    void slotThumbSizeChanged(int size);

    /** @brief Show the image selection dialog to pick files to upload to the camera. */
    void slotUpload();

    /** @brief Select the new items, then download them. */
    void slotDownloadNew();
    /** @brief Download the selected items. */
    void slotDownloadSelected();
    /** @brief Download all items. */
    void slotDownloadAll();

    /** @brief Select the new items, then download and delete them. */
    void slotDownloadAndDeleteNew();
    /** @brief Download and delete the selected items. */
    void slotDownloadAndDeleteSelected();
    /** @brief Download and delete all items. */
    void slotDownloadAndDeleteAll();

    /** @brief Delete the items already downloaded from the camera. */
    void slotDeleteAfterDownload();
    /** @brief Delete the selected items from the camera. */
    void slotDeleteSelected();
    /** @brief Select the new items, then delete them from the camera. */
    void slotDeleteNew();
    /** @brief Delete all items from the camera. */
    void slotDeleteAll();

    /** @brief Toggle the lock state of the selected camera items. */
    void slotToggleLock();
    /** @brief Mark the selected camera items as downloaded in the download history. */
    void slotMarkAsDownloaded();

    /** @brief Refresh the free-space widget after an upload completed into the camera. */
    void slotUploaded(const CamItemInfo&);
    /** @brief Handle an item downloaded from the camera: rename it, store metadata, and update the progress. */
    void slotDownloaded(const QString&, const QString&, const QString&, int);
    /** @brief Handle an item deleted from the camera and update the progress. */
    void slotDeleted(const QString&, const QString&, bool);
    /** @brief Handle an item locked on the camera and update the sidebar and the progress. */
    void slotLocked(const QString&, const QString&, bool);

    /** @brief Update the rename preview text of the first selected item. */
    void slotUpdateRenamePreview();
    /** @brief Select the items not yet downloaded from the camera. */
    void slotSelectNew();
    /** @brief Select the items locked by the camera. */
    void slotSelectLocked();
    /** @brief Restart the download progress timer while an item is being downloaded. */
    void slotProgressTimerDone();

    /** @brief Handle a selection change: update actions, rename manager, and estimated sizes. */
    void slotNewSelection(bool);
    /** @brief Update the status bar text and the sidebar depending on the current selection. */
    void slotImageSelected(const CamItemInfoList& selection, const CamItemInfoList& listAll);

    /** @brief Switch the zoom bar to preview mode when the view switched to the preview. */
    void slotSwitchedToPreview();
    /** @brief Switch the zoom bar to thumbnails mode when the view switched to the icon view. */
    void slotSwitchedToIconView();
    /** @brief Switch the zoom bar to thumbnails mode when the view switched to the map view. */
    void slotSwitchedToMapView();

    /** @brief Update the right side-bar item with metadata values received from the camera. */
    void slotMetadata(const QString& folder, const QString& file, const MetaEngineData& meta);

    /** @brief Apply a new import filter to the icon view filter model. */
    void setFilter(Filter*);

    /** @brief Show or hide the thumbbar, from the corresponding action. */
    void slotToggleShowBar();
    /** @brief Update the color-managed view action, after the ICC settings changed. */
    void slotColorManagementOptionsChanged();
    /** @brief Toggle the color-managed preview rendering and clear the thumbnails cache. */
    void slotToggleColorManagedView();
    /** @brief Open the digiKam setup dialog. */
    void slotSetup()                                      override;
    /** @brief Show the digiKam components information dialog. */
    void slotComponentsInfo()                             override;
    /** @brief Show the digiKam database statistics dialog. */
    void slotDBStat()                                     override;
    /** @brief Run the online version check. */
    void slotOnlineVersionCheck()                         override;
    /** @brief Toggle the right side-bar expansion. */
    void slotToggleRightSideBar()                         override;
    /** @brief Activate the previous right side-bar tab. */
    void slotPreviousRightSideBarTab()                    override;
    /** @brief Activate the next right side-bar tab. */
    void slotNextRightSideBarTab()                        override;

    /** @brief Re-apply the import filters and view settings after the application setup changed. */
    void slotSetupChanged();

private:

    /// @note disabled
    ImportUI(QWidget*) = delete;

private:

    class Private;
    Private* const   d = nullptr;

    static ImportUI* m_instance;
};

} // namespace Digikam
