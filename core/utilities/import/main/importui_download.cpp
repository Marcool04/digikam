/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-09-16
 * Description : Camera interface - items download management
 *
 * SPDX-FileCopyrightText: 2004-2005 by Renchi Raju <renchi dot raju at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2006-2011 by Marcel Wiesweg <marcel dot wiesweg at gmx dot de>
 * SPDX-FileCopyrightText: 2012      by Islam Wazery <wazery at ubuntu dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "importui_p.h"

namespace Digikam
{

void ImportUI::slotDownloadNew()
{
    slotSelectNew();
    QTimer::singleShot(0, this, SLOT(slotDownloadSelected()));
}

void ImportUI::slotDownloadAndDeleteNew()
{
    slotSelectNew();
    QTimer::singleShot(0, this, SLOT(slotDownloadAndDeleteSelected()));
}

void ImportUI::slotDownloadSelected()
{
    slotDownload(true, false);
}

void ImportUI::slotDownloadAndDeleteSelected()
{
    slotDownload(true, true);
}

void ImportUI::slotDownloadAll()
{
    slotDownload(false, false);
}

void ImportUI::slotDownloadAndDeleteAll()
{
    slotDownload(false, true);
}

void ImportUI::slotDownload(bool onlySelected, bool deleteAfter, Album* album)
{
    if (
        d->albumCustomizer->autoAlbumDateEnabled()                                    &&
        (d->albumCustomizer->folderDateFormat() == AlbumCustomizer::CustomDateFormat) &&
        !d->albumCustomizer->customDateFormatIsValid()
       )
    {
        QMessageBox::information(this, qApp->applicationName(),
                                 i18nc("@info", "Your custom target album date format is not valid. Please check your settings..."));
        return;
    }

    // See bug #143934: force to select all items to prevent problem.

    if (!onlySelected)
    {
        d->view->slotSelectAll();
    }

    // Update the download names.

    slotNewSelection(d->view->selectedUrls().count() > 0);

    // -- Get the destination album from digiKam library ---------------

    const PAlbum* pAlbum = nullptr;

    if (!album)
    {
        AlbumManager* const man   = AlbumManager::instance();

        // Check if default target album option is enabled.

        KSharedConfig::Ptr config = KSharedConfig::openConfig();
        KConfigGroup group        = config->group(d->configGroupName);
        bool useDefaultTarget     = group.readEntry(d->configUseDefaultTargetAlbum, false);

        if (useDefaultTarget)
        {
            const PAlbum* const pa = man->findPAlbum(group.readEntry(d->configDefaultTargetAlbumId, 0));

            if (pa)
            {
                CollectionLocation cl = CollectionManager::instance()->locationForAlbumRootId(pa->albumRootId());

                if (!cl.isAvailable() || cl.isNull())
                {
                    QMessageBox::information(this, qApp->applicationName(),
                                             i18nc("@info", "Collection which host your default target album set to process "
                                                   "download from camera device is not available. Please select another one from "
                                                   "camera configuration dialog."));
                    return;
                }
            }
            else
            {
                QMessageBox::information(this, qApp->applicationName(),
                                         i18nc("@info", "Your default target album set to process download "
                                               "from camera device is not available. Please select another one from "
                                               "camera configuration dialog."));
                return;
            }

            pAlbum = pa;
        }
        else
        {
            AlbumList list = man->currentAlbums();
            int albumId    = 0;

            if (!list.isEmpty())
            {
                albumId = group.readEntry(d->configLastTargetAlbum, list.first()->globalID());
            }

            album = man->findAlbum(albumId);

            if (album && (album->type() != Album::PHYSICAL))
            {
                album = nullptr;
            }

            QString header(i18nc("@info", "Please select the destination album from the digiKam library to "
                                 "import the camera pictures into."));

            album  = AlbumSelectDialog::selectAlbum(this, dynamic_cast<PAlbum*>(album), header);
            pAlbum = dynamic_cast<PAlbum*>(album);

            if (!pAlbum)
            {
                qCDebug(DIGIKAM_IMPORTUI_LOG) << "Destination Album is null";
                return;
            }

            group.writeEntry(d->configLastTargetAlbum, album->globalID());
        }
    }
    else
    {
        pAlbum = dynamic_cast<PAlbum*>(album);
    }

    if (!pAlbum)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Destination Album is null";
        return;
    }

    CollectionLocation cl = CollectionManager::instance()->locationForAlbumRootId(pAlbum->albumRootId());

    if (!cl.isAvailable() || cl.isNull())
    {
        QMessageBox::information(this, qApp->applicationName(),
                                 i18nc("@info", "Collection selected as the destination album to download "
                                       "from the camera device is not available. Please select another "
                                       "destination album."));
        return;
    }

    // -- Check disk space ------------------------
    // See bug #139519: Always check free space available before to
    // download items selection from camera.

    if (!checkDiskSpace(pAlbum))
    {
        return;
    }

    // -- Prepare and download camera items ------------------------
    // Since we show camera items in reverse order, downloading need to be done also in reverse order.

    downloadCameraItems(pAlbum, onlySelected, deleteAfter);
}

bool ImportUI::checkDiskSpace(const PAlbum* const pAlbum)
{
    if (!pAlbum)
    {
        return false;
    }

    qint64 fSizeBytes = 0;
    qint64 dSizeBytes = 0;
    itemsSelectionSizeInfo(fSizeBytes, dSizeBytes);
    QString albumRootPath = pAlbum->albumRootPath();
    qint64 bytesAvail     = d->albumLibraryFreeSpace->bytesAvail(albumRootPath);

    if ((bytesAvail != -1) && (dSizeBytes >= bytesAvail))
    {
        int result = QMessageBox::warning(this, i18nc("@title:window", "Insufficient Disk Space"),
                                          i18nc("@info", "There is not enough free space on the disk of the album you selected "
                                                "to download and process the selected pictures from the camera.\n\n"
                                                "Estimated space required: %1\n"
                                                "Available free space: %2\n\n"
                                                "Try Anyway?",
                                                ItemPropertiesTab::humanReadableBytesCount(dSizeBytes),
                                                ItemPropertiesTab::humanReadableBytesCount(bytesAvail)),
                                          QMessageBox::Yes | QMessageBox::No);

        if (result == QMessageBox::No)
        {
            return false;
        }
    }

    return true;
}

bool ImportUI::downloadCameraItems(const PAlbum* const pAlbum, bool onlySelected, bool deleteAfter)
{
    const CamItemInfoList& list = onlySelected ? d->view->selectedCamItemInfos()
                                               : d->view->allItems();
    DownloadSettings settings   = downloadSettings();
    QUrl url                    = pAlbum->fileUrl();
    DownloadSettingsList allItems;

    // -- Download camera items -------------------------------

    for (const CamItemInfo& info : std::as_const(list))
    {
        settings.folder     = info.folder;
        settings.file       = info.name;
        settings.mime       = info.mime;
        settings.pickLabel  = info.pickLabel;
        settings.colorLabel = info.colorLabel;
        settings.rating     = info.rating;
        settings.dest       = url.toLocalFile();

        allItems.append(settings);
    }

    if (allItems.isEmpty())
    {
        return false;
    }

    d->lastDestURL = url;
    d->statusProgressBar->setNotify(true);
    d->statusProgressBar->setProgressValue(0);
    d->statusProgressBar->setProgressTotalSteps(allItems.count());
    d->statusProgressBar->setProgressBarMode(StatusProgressBar::ProgressBarMode);

    // enable cancel action.

    d->cameraCancelAction->setEnabled(true);

    // disable settings tab here instead of slotBusy:
    // Only needs to be disabled while downloading

    d->advBox->setEnabled(false);
    d->view->setEnabled(false);

    d->deleteAfter = deleteAfter;

    d->downloadedItemList.clear();
    d->downloadedDateHash.clear();
    d->downloadedInfoHash.clear();
    d->foldersToScan.clear();

    d->controller->download(allItems);

    return true;
}

void ImportUI::slotDownloaded(const QString& folder, const QString& file, const QString& temp, int status)
{
    if (status == CamItemInfo::DownloadedYes)
    {
        QDateTime creationDate;
        QFileInfo tempInfo(temp);
        QScopedPointer<DMetadata> metadata(new DMetadata);
        QUrl downloadUrl = QUrl::fromLocalFile(tempInfo.path());

        if (metadata->load(temp, true))
        {
            creationDate = metadata->getItemDateTime();

            if (creationDate.isValid())
            {
                creationDate.setTime(creationDate.time().addMSecs(metadata->getMSecsInfo()));
            }
        }

        if (!creationDate.isValid())
        {
            QDateTime ctime = asDateTimeUTC(tempInfo.birthTime());
            QDateTime mtime = asDateTimeUTC(tempInfo.lastModified());

            if      (ctime.isValid() && mtime.isValid())
            {
                creationDate = qMin(ctime, mtime);
            }
            else if (mtime.isValid())
            {
                creationDate = mtime;
            }
            else if (ctime.isValid())
            {
                creationDate = ctime;
            }
        }

        if (!createSubAlbums(downloadUrl, tempInfo.suffix(), creationDate))
        {
            downloadUrl = QUrl::fromLocalFile(tempInfo.path());
        }

        QString dest = downloadUrl.toLocalFile() + QLatin1Char('/') + tempInfo.fileName();

        if (DMetadata::hasSidecar(temp))
        {
            QString sctemp = DMetadata::sidecarPath(temp);
            QString scdest = DMetadata::sidecarPath(dest);

            if (!DFileOperations::renameFile(sctemp, scdest))
            {
                slotLogMsg(xi18n("Failed to move sidecar file for <filename>%1</filename>", tempInfo.fileName()),
                                 DHistoryView::ErrorEntry);
            }
        }

        if (!DFileOperations::renameFile(temp, dest))
        {
            slotLogMsg(xi18n("Failed to move file for <filename>%1</filename>", tempInfo.fileName()),
                             DHistoryView::ErrorEntry);
        }

        d->downloadedItemList << dest;
        d->downloadedDateHash.insert(dest, creationDate);
        d->downloadedInfoHash.insert(dest, qMakePair(folder, file));

        if (!d->foldersToScan.contains(downloadUrl.toLocalFile()))
        {
            d->foldersToScan << downloadUrl.toLocalFile();
        }
    }

    if (
        (status == CamItemInfo::DownloadedYes) ||
        (status == CamItemInfo::DownloadFailed)
       )
    {
        int curr = d->statusProgressBar->progressValue();
        d->statusProgressBar->setProgressValue(curr + 1);
    }

    CamItemInfo& info = d->view->camItemInfoRef(folder, file);

    if (!info.isNull())
    {
        setDownloaded(info, status);

        bool previewItems = ImportSettings::instance()->getPreviewItemsWhileDownload();

        if (status == CamItemInfo::DownloadStarted && previewItems)
        {
            Q_EMIT signalPreviewRequested(info, true);
        }

        if (d->rightSideBar->url() == info.url())
        {
            updateRightSideBar(info);
        }

        if (info.downloaded == CamItemInfo::DownloadedYes)
        {
            CoreDbDownloadHistory::setDownloaded(QString::fromUtf8(d->controller->cameraMD5ID()),
                                                 info.name,
                                                 info.size,
                                                 info.ctime);
        }
    }

    // Download all items is complete ?

    if (d->statusProgressBar->progressValue() == d->statusProgressBar->progressTotalSteps())
    {
        if (d->deleteAfter)
        {
            // No need passive pop-up here, because we will ask to confirm items deletion with dialog.

            QTimer::singleShot(0, this, SLOT(slotDeleteAfterDownload()));
        }

        postProcessAfterDownload();
    }
}

void ImportUI::setDownloaded(CamItemInfo& itemInfo, int status)
{
    itemInfo.downloaded = status;
    d->progressValue    = 0;

    if (itemInfo.downloaded == CamItemInfo::DownloadStarted)
    {
        d->progressTimer->start(500);
    }
    else
    {
        d->progressTimer->stop();
    }
}

void ImportUI::slotProgressTimerDone()
{
    d->progressTimer->start(300);
}

bool ImportUI::createSubAlbums(QUrl& downloadUrl, const QString& suffix, const QDateTime& dateTime)
{
    bool success = true;

    if (d->albumCustomizer->autoAlbumDateEnabled())
    {
        success &= createDateBasedSubAlbum(downloadUrl, dateTime);
    }

    if (d->albumCustomizer->autoAlbumExtEnabled())
    {
        success &= createExtBasedSubAlbum(downloadUrl, suffix, dateTime.date());
    }

    return success;
}

bool ImportUI::createSubAlbum(QUrl& downloadUrl, const QString& subalbum, const QDate& date)
{
    QString errMsg;

    if (!createAutoAlbum(downloadUrl, subalbum, date, errMsg))
    {
        slotLogMsg(errMsg, DHistoryView::ErrorEntry);

        return false;
    }

    downloadUrl = downloadUrl.adjusted(QUrl::StripTrailingSlash);
    downloadUrl.setPath(downloadUrl.path() + QLatin1Char('/') + subalbum);

    return true;
}

bool ImportUI::createDateBasedSubAlbum(QUrl& downloadUrl, const QDateTime& dateTime)
{
    QString dirName;

    switch (d->albumCustomizer->folderDateFormat())
    {
        case AlbumCustomizer::TextDateFormat:
        {
            dirName = dateTime.date().toString(Qt::TextDate);
            break;
        }

        case AlbumCustomizer::LocalDateFormat:
        {
            dirName = QLocale().toString(dateTime, QLocale::ShortFormat);
            break;
        }

        case AlbumCustomizer::IsoDateFormat:
        {
            dirName = dateTime.date().toString(Qt::ISODate);
            break;
        }

        default:        // Custom
        {
            dirName = dateTime.date().toString(d->albumCustomizer->customDateFormat());
            break;
        }
    }

    return createSubAlbum(downloadUrl, dirName, dateTime.date());
}

bool ImportUI::createExtBasedSubAlbum(QUrl& downloadUrl, const QString& suffix, const QDate& date)
{
    // We use the target file suffix to compute sub-albums name to take a care about
    // conversion on the fly option.

    QString subAlbum = suffix.toUpper();

    if      (
             (subAlbum == QLatin1String("JPEG")) ||
             (subAlbum == QLatin1String("JPE"))
            )
    {
        subAlbum = QLatin1String("JPG");
    }
    else if (subAlbum == QLatin1String("TIFF"))
    {
        subAlbum = QLatin1String("TIF");
    }
    else if (
             (subAlbum == QLatin1String("MPEG")) ||
             (subAlbum == QLatin1String("MPE"))  ||
             (subAlbum == QLatin1String("MTS"))
            )
    {
        subAlbum = QLatin1String("MPG");
    }

    return createSubAlbum(downloadUrl, subAlbum, date);
}

bool ImportUI::createAutoAlbum(const QUrl& parentURL, const QString& sub,
                               const QDate& date, QString& errMsg) const
{
    QUrl url(parentURL);
    url = url.adjusted(QUrl::StripTrailingSlash);
    url.setPath(url.path() + QLatin1Char('/') + sub);

    // first stat to see if the album exists

    QFileInfo info(url.toLocalFile());

    if (info.exists())
    {
        // now check if its really a directory

        if (info.isDir())
        {
            return true;
        }
        else
        {
            errMsg = i18nc("@info", "A file with the same name (\"%1\") already exists in folder \"%2\".",
                           sub, QDir::toNativeSeparators(parentURL.toLocalFile()));
            return false;
        }
    }

    // looks like the directory does not exist, try to create it.
    // First we make sure that the parent exists.

    PAlbum* parent = AlbumManager::instance()->findPAlbum(parentURL);

    if (!parent)
    {
        errMsg = i18nc("@info", "Failed to find Album for path \"%1\".",
                       QDir::toNativeSeparators(parentURL.toLocalFile()));
        return false;
    }

    // Create the album, with any parent albums required for the structure

    QUrl albumUrl(parentURL);
    const auto dirs = sub.split(QLatin1Char('/'), Qt::SkipEmptyParts);

    for (const QString& folder : dirs)
    {
        albumUrl      = albumUrl.adjusted(QUrl::StripTrailingSlash);
        albumUrl.setPath(albumUrl.path() + QLatin1Char('/') + folder);

        PAlbum* album = AlbumManager::instance()->findPAlbum(albumUrl);

        if (!album)
        {
            album = AlbumManager::instance()->createPAlbum(parent, folder, QString(), date, QString(), errMsg);

            if (!album)
            {
                return false;
            }
        }

        parent = album;
    }

    return true;
}

} // namespace Digikam
