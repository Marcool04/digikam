/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-09-16
 * Description : Camera interface - post-processing of downloaded items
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

void ImportUI::postProcessAfterDownload()
{
    if (d->downloadedItemList.isEmpty())
    {
        return;
    }

    KSharedConfig::Ptr config              = KSharedConfig::openConfig();
    KConfigGroup group                     = config->group(d->configGroupName);
    SetupCamera::ConflictRule conflictRule = (SetupCamera::ConflictRule)group.readEntry(d->configFileSaveConflictRule,
                                                                                        (int)SetupCamera::DIFFNAME);

    // Is auto-rotate option checked?

    bool autoRotate = downloadSettings().autoRotate;
    QList<ParseSettings> renameFiles;
    QStringList renamedItemsList;

    for (const QString& srcFile : std::as_const(d->downloadedItemList))
    {
        ParseSettings parseSettings;

        parseSettings.fileUrl      = QUrl::fromLocalFile(srcFile);
        parseSettings.creationTime = d->downloadedDateHash.value(srcFile);
        renameFiles.append(parseSettings);
    }

    d->renameCustomizer->renameManager()->reset();
    d->renameCustomizer->renameManager()->setCutFileName(39);
    d->renameCustomizer->renameManager()->addFiles(renameFiles);
    d->renameCustomizer->renameManager()->parseFiles();

    for (const QString& srcFile : std::as_const(d->downloadedItemList))
    {
        QFileInfo srcInfo(srcFile);

        QString newName;
        QString orgName = srcInfo.fileName().mid(39);

        if (d->renameCustomizer->useDefault())
        {
            newName = d->renameCustomizer->newName(orgName);
        }
        else
        {
            newName = d->renameCustomizer->newName(srcFile);
        }

        if (newName == srcInfo.fileName())
        {
            newName = orgName;
        }

        QString dstFile = srcInfo.path() + QLatin1Char('/') + newName;
        QFileInfo dstInfo(dstFile);

        if      (dstInfo.exists() && (conflictRule == SetupCamera::SKIPFILE))
        {
            QFile::remove(srcFile);

            slotLogMsg(xi18n("Skipped file <filename>%1</filename>", dstInfo.fileName()),
                       DHistoryView::WarningEntry);

            QPair<QString, QString> fPair = d->downloadedInfoHash.value(srcFile);
            CamItemInfo& info             = d->view->camItemInfoRef(fPair.first,
                                                                    fPair.second);

            if (!info.isNull())
            {
                setDownloaded(info, CamItemInfo::DownloadedNo);
            }

            continue;
        }
        else if (conflictRule != SetupCamera::OVERWRITE)
        {
            bool newurl = false;
            dstFile     = DFileOperations::getUniqueFileUrl(QUrl::fromLocalFile(dstFile), &newurl).toLocalFile();
            dstInfo     = QFileInfo(dstFile);

            if (newurl)
            {
                slotLogMsg(xi18n("Rename file to <filename>%1</filename>", dstInfo.fileName()),
                                 DHistoryView::WarningEntry);
            }
        }

        // move the file to the destination file

        if (DMetadata::hasSidecar(srcFile))
        {
            QString sctemp = DMetadata::sidecarPath(srcFile);
            QString scdest = DMetadata::sidecarPath(dstFile);

            qCDebug(DIGIKAM_IMPORTUI_LOG) << "File" << sctemp << " has a sidecar, renaming it to " << scdest;

            // remove scdest file if it exist

            if ((sctemp != scdest) && QFile::exists(sctemp) && QFile::exists(scdest))
            {
                QFile::remove(scdest);
            }

            if (!DFileOperations::renameFile(sctemp, scdest))
            {
                slotLogMsg(xi18n("Failed to save sidecar file for <filename>%1</filename>", dstInfo.fileName()),
                           DHistoryView::ErrorEntry);
            }
        }

        // remove dest file if it exist

        if ((srcFile != dstFile) && QFile::exists(srcFile) && QFile::exists(dstFile))
        {
            QFile::remove(dstFile);
        }

        if (!DFileOperations::renameFile(srcFile, dstFile))
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Renaming " << srcFile << " to " << dstFile << " failed";

            // rename failed. delete the temp file

            QFile::remove(srcFile);

            slotLogMsg(xi18n("Failed to download <filename>%1</filename>", dstInfo.fileName()),
                       DHistoryView::ErrorEntry);
        }
        else
        {
            renamedItemsList << dstFile;
        }
    }

    NewItemsFinder* const tool = new NewItemsFinder(NewItemsFinder::ScheduleCollectionScan, d->foldersToScan);
    tool->start();

    d->foldersToScan.clear();
    d->downloadedItemList.clear();
    d->downloadedDateHash.clear();
    d->downloadedInfoHash.clear();

    // Pop-up a notification to inform user when all is done,
    // and inform if auto-rotation will take place.

    if (autoRotate)
    {
        d->waitAutoRotate = true;

        connect(tool, &NewItemsFinder::signalComplete,
                this, [this, renamedItemsList]()
            {
                ItemInfoList infoList;

                for (const QString& dstFile : std::as_const(renamedItemsList))
                {
                    ItemInfo itemInfo = ItemInfo::fromLocalFile(dstFile);

                    if (itemInfo.format() == QLatin1String("JPG"))
                    {
                        infoList << itemInfo;
                    }
                }

                if (!infoList.isEmpty())
                {
                    FileActionMngr::instance()->transform(infoList, MetaEngineRotation::NoTransformation);
                }

                if (d->waitAutoRotate)
                {
                    d->waitAutoRotate = false;
                }
                else
                {
                    close();
                }
            }
        );

        DNotificationWrapper(QLatin1String("cameradownloaded"),
                             i18nc("@info Popup notification",
                                   "Images download finished, you can now detach "
                                   "your camera while the images are auto-rotated"),
                             this, windowTitle());
    }
    else
    {
        DNotificationWrapper(QLatin1String("cameradownloaded"),
                             i18nc("@info Popup notification",
                                   "Images download finished"),
                             this, windowTitle());
    }
}

} // namespace Digikam
