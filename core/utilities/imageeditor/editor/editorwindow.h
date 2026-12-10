/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2006-01-20
 * Description : core image editor GUI implementation
 *
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2009-2011 by Andi Clemens <andi dot clemens at gmail dot com>
 * SPDX-FileCopyrightText: 2015      by Mohamed_Anwer <m_dot_anwer at gmx dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#pragma once

// C++ includes

#include <queue>

// Qt includes

#include <QColor>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QProgressDialog>
#include <QUrl>

// Local includes

#include "digikam_export.h"
#include "digikam_config.h"
#include "thumbbardock.h"
#include "previewtoolbar.h"
#include "savingcontext.h"
#include "dxmlguiwindow.h"

class QSplitter;
class QMenu;
class QAction;

class KSelectAction;
class KToolBarPopupAction;

namespace Digikam
{

class DAdjustableLabel;
class DCategorizedView;
class Canvas;
class DImageHistory;
class EditorTool;
class EditorStackView;
class ExposureSettingsContainer;
class IOFileSettings;
class ICCSettingsContainer;
class Sidebar;
class SidebarSplitter;
class StatusProgressBar;
class VersionManager;
class VersionFileOperation;
class IccProfile;

/**
 * The core image editor window: base class hosting the image canvas, the editor tools,
 * and the standard image workflow (loading, saving, and versioning).
 */
class DIGIKAM_EXPORT EditorWindow : public DXmlGuiWindow
{
    Q_OBJECT

public:

    /**
     * The image transformation types handled by the editor window.
     */
    enum TransformType
    {
        /**
         * Rotate the image 90 degrees to the left.
         */
        RotateLeft,
        /**
         * Rotate the image 90 degrees to the right.
         */
        RotateRight,
        /**
         * Rotate the image following the orientation metadata.
         */
        RotateAuto,
        /**
         * Flip the image horizontally.
         */
        FlipHorizontal,
        /**
         * Flip the image vertically.
         */
        FlipVertical
    };

    /**
     * The name of the configuration group hosting the editor window settings.
     */
    const static QString CONFIG_GROUP_NAME;

public:

    /**
     * Create the core image editor window with the given object name and parent widget.
     */
    explicit EditorWindow(const QString& name, QWidget* const parent = nullptr);
    /**
     * Destroys the editor window.
     */
    ~EditorWindow()                                       override;

public:

    /**
     * Register the editor plugins actions in the given XML GUI DOM document.
     */
    void registerExtraPluginsActions(QString& dom)        override;
    /**
     * Load the given editor tool in the window.
     */
    void loadTool(EditorTool* const tool);
    /**
     * Return true if the editor actions are currently enabled.
     */
    bool actionEnabledState()                       const;

public Q_SLOTS:

    /**
     * Slot to show the digiKam configuration dialog.
     */
    void slotSetup()                                      override = 0;
    /**
     * Slot to show the setup page dedicated to the color management.
     */
    virtual void slotSetupICC()                                    = 0;

Q_SIGNALS:

    /**
     * Signal emitted when the selection on the canvas has changed.
     */
    void signalSelectionChanged(const QRect&);
    /**
     * Signal emitted when there is no current item to edit.
     */
    void signalNoCurrentItem();
    /**
     * Signal emitted when the preview mode has changed.
     */
    void signalPreviewModeChanged(int);
    /**
     * Signal emitted when an editor tool has been applied.
     */
    void signalToolApplied();

protected:

    bool                      m_nonDestructive                  = true;
    bool                      m_setExifOrientationTag           = true;
    bool                      m_editingOriginalImage            = true;
    bool                      m_actionEnabledState              = false;

    DAdjustableLabel*         m_resLabel                        = nullptr;

    QColor                    m_bgColor;

    SidebarSplitter*          m_splitter                        = nullptr;

    QAction*                  m_openVersionAction               = nullptr;
    QAction*                  m_saveAction                      = nullptr;
    QAction*                  m_saveAsAction                    = nullptr;
    KToolBarPopupAction*      m_saveNewVersionAction            = nullptr;
    QAction*                  m_saveCurrentVersionAction        = nullptr;
    QAction*                  m_saveNewVersionAsAction          = nullptr;
    QMenu*                    m_saveNewVersionInFormatAction    = nullptr;
    QAction*                  m_exportAction                    = nullptr;
    QAction*                  m_revertAction                    = nullptr;
    QAction*                  m_discardChangesAction            = nullptr;
    QAction*                  m_fileDeleteAction                = nullptr;
    QAction*                  m_forwardAction                   = nullptr;
    QAction*                  m_backwardAction                  = nullptr;

    QAction*                  m_lastAction                      = nullptr;
    QAction*                  m_firstAction                     = nullptr;

    QAction*                  m_applyToolAction                 = nullptr;
    QAction*                  m_closeToolAction                 = nullptr;

    QAction*                  m_showBarAction                   = nullptr;

    KToolBarPopupAction*      m_undoAction                      = nullptr;
    KToolBarPopupAction*      m_redoAction                      = nullptr;

    QMenu*                    m_contextMenu                     = nullptr;
    QMenu*                    m_servicesMenu                    = nullptr;
    QAction*                  m_serviceAction                   = nullptr;

    EditorStackView*          m_stackView                       = nullptr;
    Canvas*                   m_canvas                          = nullptr;
    StatusProgressBar*        m_nameLabel                       = nullptr;
    IOFileSettings*           m_IOFileSettings                  = nullptr;
    QPointer<QProgressDialog> m_savingProgressDialog            = nullptr;

    SavingContext             m_savingContext;

    QString                   m_formatForRAWVersioning;
    QString                   m_formatForSubversions;

    /// @note using QVector to store transforms
    QVector<TransformType>    m_transformQue;

protected:

    /**
     * The behavior to adopt when the user is asked to save an image: ask if needed,
     * silently overwrite, or always save under a new name or as a new version.
     */
    enum SaveAskMode
    {
        AskIfNeeded,
        OverwriteWithoutAsking,
        AlwaysSaveAs,
        SaveVersionWithoutAsking = OverwriteWithoutAsking,
        AlwaysNewVersion         = AlwaysSaveAs
    };

protected:

    /**
     * Save the standard editor settings to the configuration.
     */
    void saveStandardSettings();
    /**
     * Read the standard editor settings from the configuration.
     */
    void readStandardSettings();
    /**
     * Apply the standard editor settings to the canvas.
     */
    void applyStandardSettings();
    /**
     * Apply the file I/O settings to the image loading and saving contexts.
     */
    void applyIOSettings();
    /**
     * Apply the color management settings to the canvas.
     */
    void applyColorManagementSettings();

    /**
     * Create the standard connections between the editor widgets.
     */
    void setupStandardConnections();
    /**
     * Create the standard editor actions.
     */
    void setupStandardActions();
    /**
     * Create the editor status bar widgets.
     */
    void setupStatusBar();
    /**
     * Create the canvas context menu.
     */
    void setupContextMenu();
    /**
     * Create the menu action hosting the list of editor tools.
     */
    void setupSelectToolsAction();
    /**
     * Enable or disable the standard editor actions.
     */
    void toggleStandardActions(bool val);
    /**
     * Enable or disable the zoom actions. Only tools based on imageregionwidget support zooming.
     */
    void toggleZoomActions(bool val);
    /**
     * Toggle the editor actions following the non-destructive mode.
     */
    void toggleNonDestructiveActions();
    /**
     * Enable or disable the actions dedicated to the given editor tool.
     */
    void toggleToolActions(EditorTool* tool = nullptr);

    /**
     * Ask the user to overwrite the current image file. Return true if overwriting is confirmed.
     */
    bool promptForOverWrite();

    /**
     * Ask the user to delete the image file at the given url. Return true if the file shall be deleted.
     */
    bool promptUserDelete(const QUrl& url);
    /**
     * Ask the user to save the modified image file at the given url. Return true if the file shall be saved.
     */
    bool promptUserSave(const QUrl& url, SaveAskMode mode = AskIfNeeded, bool allowCancel = true);
    /**
     * Block until the current saving operation has completed. Return true on success.
     */
    bool waitForSavingToComplete();
    /**
     * Start saving the current image to the given url.
     */
    void startingSave(const QUrl& url);
    /**
     * Start saving the current image under a new name to the given url. Return true on success.
     */
    bool startingSaveAs(const QUrl& url);
    /**
     * Start saving the current image as the current version to the given url. Return true on success.
     */
    bool startingSaveCurrentVersion(const QUrl& url);
    /**
     * Start saving the current image as a new version to the given url. Return true on success.
     */
    bool startingSaveNewVersion(const QUrl& url);
    /**
     * Start saving a new image version under a new name to the given url. Return true on success.
     */
    bool startingSaveNewVersionAs(const QUrl& url);
    /**
     * Start saving a new image version to the given url in the given file format. Return true on success.
     */
    bool startingSaveNewVersionInFormat(const QUrl& url, const QString& format);
    /**
     * Check the write permissions on the image file at the given url. Return true if the file is writable.
     */
    bool checkPermissions(const QUrl& url);
    /**
     * Check if the image file at the given url already exists. Return true if overwriting is allowed.
     */
    bool checkOverwrite(const QUrl& url);
    /**
     * Move a local file from src to dest. Return true on success.
     */
    bool moveLocalFile(const QString& src, const QString& dest);
    /**
     * Called when the current save file move operation has finished with the given success state.
     */
    void movingSaveFileFinished(bool successful);
    /**
     * Apply the color management transform to the current image.
     */
    void colorManage();
    /**
     * Show the progress dialog of the current saving operation.
     */
    void execSavingProgressDialog();

    /**
     * Reset the origin state of the edited image.
     */
    void resetOrigin();
    /**
     * Reset the origin state after the editor has switched to another image file.
     */
    void resetOriginSwitchFile();

    /**
     * Add the system services menu able to open the given image url.
     */
    void addServicesMenuForUrl(const QUrl& url);
    /**
     * Open the image at the given url with the application defined by the given service action.
     */
    void openWith(const QUrl& url, QAction* action);

    /**
     * Return the sidebar splitter of the editor window.
     */
    SidebarSplitter*           sidebarSplitter()    const;
    /**
     * Return the editor stack view hosting the canvas.
     */
    EditorStackView*           editorStackView()    const;
    /**
     * Return the exposure settings container of the editor.
     */
    ExposureSettingsContainer* exposureSettings()   const;

    /**
     * Return the version file operation to save the image at the given url, forking a new version if requested.
     */
    VersionFileOperation saveVersionFileOperation(const QUrl& url, bool fork);
    /**
     * Return the version file operation to save the image to the given location and format under a new name.
     */
    VersionFileOperation saveAsVersionFileOperation(const QUrl& url, const QUrl& saveLocation, const QString& format);
    /**
     * Return the version file operation to save the image at the given url in the given file format.
     */
    VersionFileOperation saveInFormatVersionFileOperation(const QUrl& url, const QString& format);

    /**
     * Return true if an original image is available to restore.
     */
    virtual bool hasOriginalToRestore();
    /**
     * Return the given image history resolved with the current state of the editor.
     */
    virtual DImageHistory resolvedImageHistory(const DImageHistory& history);

    /**
     * Move the saved temporary file to its destination.
     */
    virtual void moveFile();
    /**
     * Finish the current saving operation with the given success state.
     */
    virtual void finishSaving(bool success);

    /**
     * Read the editor window settings from the configuration.
     */
    virtual void readSettings();
    /**
     * Save the editor window settings to the configuration.
     */
    virtual void saveSettings();
    /**
     * Enable or disable all editor actions.
     */
    virtual void toggleActions(bool val);

    /**
     * Return the thumb bar dock of the editor window.
     */
    virtual ThumbBarDock* thumbBar()                const = 0;
    /**
     * Return the right sidebar of the editor window.
     */
    virtual Sidebar* rightSideBar()                 const = 0;

    /**
     * Create the connections specific to the editor window subclass.
     */
    virtual void setupConnections()                       = 0;
    /**
     * Create the actions specific to the editor window subclass.
     */
    virtual void setupActions()                           = 0;
    /**
     * Build the user interface specific to the editor window subclass.
     */
    virtual void setupUserArea()                          = 0;

    /**
     * Add the services menu specific to the editor window subclass.
     */
    virtual void addServicesMenu()                        = 0;

    /**
     * Return the version manager used to version the current image.
     */
    virtual VersionManager* versionManager()        const;

    /**
     * Hook method that subclasses must implement to return the destination url
     * of the image to save. This may also be a remote url.
     *
     * This method will only be called while saving.
     *
     * @return destination for the file that is currently being saved.
     */
    virtual QUrl saveDestinationUrl()                     = 0;

    /**
     * Hook called when the current image has been saved.
     */
    virtual void saveIsComplete()                         = 0;
    /**
     * Hook called when the current image has been saved under a new name.
     */
    virtual void saveAsIsComplete()                       = 0;
    /**
     * Hook called when a new version of the current image has been saved.
     */
    virtual void saveVersionIsComplete()                  = 0;

protected Q_SLOTS:

    /**
     * Slot to fill the undo popup menu before it is shown.
     */
    void slotAboutToShowUndoMenu();
    /**
     * Slot to fill the redo popup menu before it is shown.
     */
    void slotAboutToShowRedoMenu();

    /**
     * Slot called when the selection state on the canvas has changed.
     */
    void slotSelected(bool);

    /**
     * Slot to update the progress while the current image is loading.
     */
    void slotLoadingProgress(const QString& filePath, float progress);
    /**
     * Slot to update the progress while the current image is saving.
     */
    void slotSavingProgress(const QString& filePath, float progress);

    /**
     * Slot called when the name label cancel button is pressed, to abort the current operation.
     */
    void slotNameLabelCancelButtonPressed();

    /**
     * Slot to show the libraries information dialog.
     */
    void slotComponentsInfo()                             override;

    /**
     * Slot called when the editor prepares to load the current image.
     */
    virtual void slotPrepareToLoad();
    /**
     * Slot called when the loading of the current image has started.
     */
    virtual void slotLoadingStarted(const QString& filename);
    /**
     * Slot called when the loading of the current image has finished with the given success state.
     */
    virtual void slotLoadingFinished(const QString& filename, bool success);
    /**
     * Slot called when the saving of the current image has started.
     */
    virtual void slotSavingStarted(const QString& filename);
    /**
     * Slot called when the origin of the current image file has changed.
     */
    virtual void slotFileOriginChanged(const QString& filePath);
    /**
     * Slot to discard the changes of the current image.
     */
    virtual void slotDiscardChanges();
    /**
     * Slot to open the original image.
     */
    virtual void slotOpenOriginal();

    /**
     * Slot to save the current image, or save it under a new name if it is read-only.
     */
    virtual bool saveOrSaveAs();

    /**
     * Save the current image under a new name. Return true on success.
     */
    virtual bool saveAs()                                 = 0;
    /**
     * Save the current image. Return true on success.
     */
    virtual bool save()                                   = 0;
    /**
     * Save the current image as a new version. Return true on success.
     */
    virtual bool saveNewVersion()                         = 0;
    /**
     * Save the current image as the current version. Return true on success.
     */
    virtual bool saveCurrentVersion()                     = 0;
    /**
     * Save a new version of the current image under a new name. Return true on success.
     */
    virtual bool saveNewVersionAs()                       = 0;
    /**
     * Save a new version of the current image in the given file format. Return true on success.
     */
    virtual bool saveNewVersionInFormat(const QString&)   = 0;
    /**
     * Slot to open the current image with the default application.
     */
    virtual void slotFileWithDefaultApplication()         = 0;
    /**
     * Slot to delete the current image.
     */
    virtual void slotDeleteCurrentItem()                  = 0;
    /**
     * Slot to navigate backward to the previous image.
     */
    virtual void slotBackward()                           = 0;
    /**
     * Slot to navigate forward to the next image.
     */
    virtual void slotForward()                            = 0;
    /**
     * Slot to jump to the first image.
     */
    virtual void slotFirst()                              = 0;
    /**
     * Slot to jump to the last image.
     */
    virtual void slotLast()                               = 0;
    /**
     * Slot to update the current image information in the editor.
     */
    virtual void slotUpdateItemInfo()                     = 0;
    /**
     * Slot called when the current image is modified.
     */
    virtual void slotChanged()                            = 0;
    /**
     * Slot to show the canvas context menu.
     */
    virtual void slotContextMenu()                        = 0;
    /**
     * Slot to revert the current image to the original file.
     */
    virtual void slotRevert()                             = 0;
    /**
     * Slot to handle the items dropped in the editor window.
     */
    virtual void slotAddedDropedItems(QDropEvent* e)      = 0;
    /**
     * Slot to open the current image with the selected service action.
     */
    virtual void slotOpenWith(QAction* action = nullptr)  = 0;

private Q_SLOTS:

    void slotSetUnderExposureIndicator(bool);
    void slotSetOverExposureIndicator(bool);
    void slotColorManagementOptionsChanged();
    void slotToggleColorManagedView();
    void slotSoftProofingOptions();
    void slotUpdateSoftProofingState();
    void slotSavingFinished(const QString& filename, bool success);
    void slotZoomTo100Percents();
    void slotZoomChanged(bool isMax, bool isMin, double zoom);
    void slotSelectionChanged(const QRect& sel);
    void slotSelectionSetText(const QRect& sel);
    void slotToggleFitToWindow();
    void slotToggleOffFitToWindow();
    void slotFitToSelect();
    void slotIncreaseZoom();
    void slotDecreaseZoom();
    void slotCloseTool();
    void slotApplyTool();
    void slotUndoStateChanged();
    void slotThemeChanged();
    void slotToggleRightSideBar()                         override;
    void slotPreviousRightSideBarTab()                    override;
    void slotNextRightSideBarTab()                        override;
    void slotToolDone();

    void slotRotateLeftIntoQue();
    void slotRotateRightIntoQue();
    void slotRotateAutoIntoQue();
    void slotFlipHIntoQue();
    void slotFlipVIntoQue();

private:

    void enterWaitingLoop();
    void quitWaitingLoop();
    void showSideBars(bool visible)                       override;
    void showThumbBar(bool visible)                       override;
    void customizedFullScreenMode(bool set)               override;
    bool thumbbarVisibility() const                       override;
    void setColorManagedViewIndicatorToolTip(bool available, bool cmv);
    void setUnderExposureToolTip(bool uei);
    void setOverExposureToolTip(bool oei);

    void setToolStartProgress(const QString& toolName);
    void setToolProgress(int progress);
    void setToolStopProgress();

    void setToolInfoMessage(const QString& txt);

    bool startingSaveVersion(const QUrl& url, bool subversion, bool saveas, const QString& format);

    void setPreviewModeMask(int mask);
    PreviewToolBar::PreviewMode previewMode()       const;

    bool showFileSaveDialog(const QUrl& initialUrl, QUrl& newURL);

    /**
     * Sets up a temp file to save image contents to and updates the saving
     * context to use this file
     *
     * @param url file to save the image to
     */
    void setupTempSaveFile(const QUrl& url);

    /**
     * Sets the format to use in the saving context. Therefore multiple sources
     * are used starting with the extension found in the save dialog.
     *
     * @param filter the filter selected in the dialog
     * @param targetUrl target url selected for the file to save
     * @return The valid extension which could be found, or a null string
     */
    QString selectValidSavingFormat(const QUrl& targetUrl);

    void addAction2ContextMenu(const QString& actionName, bool addDisabled = false);

private:

    class Private;
    Private* const d = nullptr;

    friend class EditorToolIface;
};

} // namespace Digikam
