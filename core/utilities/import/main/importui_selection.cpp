/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-09-16
 * Description : Camera interface - items selection and rename preview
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

void ImportUI::slotSelectNew()
{
    CamItemInfoList toBeSelected;
    const auto infs = d->view->allItems();

    for (const CamItemInfo& info: infs)
    {
        if (info.downloaded == CamItemInfo::DownloadedNo)
        {
            toBeSelected << info;
        }
    }

    d->view->setSelectedCamItemInfos(toBeSelected);
}

void ImportUI::slotSelectLocked()
{
    CamItemInfoList toBeSelected;
    const auto infs = d->view->allItems();

    for (const CamItemInfo& info : infs)
    {
        if (info.writePermissions == 0)
        {
            toBeSelected << info;
        }
    }

    d->view->setSelectedCamItemInfos(toBeSelected);
}

void ImportUI::slotNewSelection(bool hasSelection)
{
    updateActions();

    const CamItemInfoList& list = d->view->selectedCamItemInfos();

    if (hasSelection && !list.isEmpty())
    {
        QList<ParseSettings> renameFiles;
        const CamItemInfo& info = list.constFirst();

        ParseSettings parseSettings;

        parseSettings.fileUrl      = info.url();
        parseSettings.creationTime = info.ctime;
        renameFiles.append(parseSettings);

        d->renameCustomizer->renameManager()->reset();
        d->renameCustomizer->renameManager()->addFiles(renameFiles);
        d->renameCustomizer->renameManager()->parseFiles();

        slotUpdateRenamePreview();
    }
    else
    {
        d->renameCustomizer->renameManager()->reset();
        d->renameCustomizer->setPreviewText(QString());
    }

    qint64 fSizeBytes = 0;
    qint64 dSizeBytes = 0;
    itemsSelectionSizeInfo(fSizeBytes, dSizeBytes);
    d->albumLibraryFreeSpace->setEstimatedDSizeBytes(dSizeBytes);
}

void ImportUI::slotImageSelected(const CamItemInfoList& selection, const CamItemInfoList& listAll)
{
    if (d->cameraCancelAction->isEnabled())
    {
        return;
    }

    int num_images = listAll.count();

    switch (selection.count())
    {
        case 0:
        {
            d->statusBarText = i18ncp("@info:status",
                                      "No item selected (%1 item)",
                                      "No item selected (%1 items)",
                                      num_images);

            d->rightSideBar->slotNoCurrentItem();
            break;
        }

        case 1:
        {
            // if selected item is in the list of item which will be deleted, set no current item

            if (!d->currentlyDeleting.contains(selection.first().folder + selection.first().name))
            {
                updateRightSideBar(selection.first());

                int index = listAll.indexOf(selection.first()) + 1;

                d->statusBarText = i18nc("@info:status Filename of first selected item of number of items",
                                         "\"%1\" (%2 of %3)",
                                         selection.first().url().fileName(), index, num_images);
            }
            else
            {
                d->rightSideBar->slotNoCurrentItem();
                d->statusBarText = i18ncp("@info:status",
                                          "No item selected (%1 item)",
                                          "No item selected (%1 items)",
                                          num_images);
            }

            break;
        }

        default:
        {
            d->statusBarText = i18ncp("@info:status", "%2/%1 item selected",
                                      "%2/%1 items selected",
                                      num_images, selection.count());
            break;
        }
    }

    d->statusProgressBar->setProgressBarMode(StatusProgressBar::TextMode, d->statusBarText);
}

void ImportUI::slotUpdateRenamePreview()
{
    const CamItemInfoList& list = d->view->selectedCamItemInfos();

    if (list.isEmpty())
    {
       d->renameCustomizer->setPreviewText(QString());

       return;
    }

    const CamItemInfo& info   = list.constFirst();
    DownloadSettings settings = downloadSettings();

    if (info.isNull())
    {
        d->renameCustomizer->setPreviewText(QString());

        return;
    }

    QString newName = info.name;

    if      (d->renameCustomizer->useDefault())
    {
        newName = d->renameCustomizer->newName(info.name);
    }
    else if (d->renameCustomizer->isEnabled())
    {
        newName = d->renameCustomizer->newName(info.url().toLocalFile());
    }

    if (settings.convertJpeg && info.mime == QLatin1String("image/jpeg"))
    {
        QFileInfo     fi(newName);
        QString ext = fi.suffix();

        if (!ext.isEmpty())
        {
            if      (ext[0].isUpper() && ext[ext.length()-1].isUpper())
            {
                ext = settings.losslessFormat.toUpper();
            }
            else if (ext[0].isUpper())
            {
                ext    = settings.losslessFormat.toLower();
                ext[0] = ext[0].toUpper();
            }
            else
            {
                ext = settings.losslessFormat.toLower();
            }

            newName = fi.completeBaseName() + QLatin1Char('.') + ext;
        }
        else
        {
            newName = newName + QLatin1Char('.') + settings.losslessFormat.toLower();
        }
    }

#ifdef HAVE_JXL

    else if (settings.convertDng && info.mime == QLatin1String("image/x-raw"))
    {
        QFileInfo     fi(newName);
        QString ext = fi.suffix();

        if (!ext.isEmpty())
        {
            if      (ext[0].isUpper() && (ext[ext.length()-1].isUpper() || ext[ext.length()-1].isDigit()))
            {
                ext = QLatin1String("DNG");
            }
            else if (ext[0].isUpper())
            {
                ext = QLatin1String("Dng");
            }
            else
            {
                ext = QLatin1String("dng");
            }

            newName = fi.completeBaseName() + QLatin1Char('.') + ext;
        }
        else
        {
            newName = newName + QLatin1Char('.') + QLatin1String("dng");
        }
    }

#endif

    CamItemInfo& refInfo = d->view->camItemInfoRef(info.folder, info.name);

    if (!refInfo.isNull())
    {
        d->renameCustomizer->setPreviewText(newName);
        refInfo.downloadName = newName;
    }
}

// FIXME: the new pictures are marked by CameraHistoryUpdater which is not working yet.

void ImportUI::itemsSelectionSizeInfo(qint64& fSizeBytes, qint64& dSizeBytes)
{
    fSizeBytes = 0;  // Files size
    dSizeBytes = 0;  // Estimated space requires to download and process files.

    const QList<QUrl>& selected = d->view->selectedUrls();
    DownloadSettings settings   = downloadSettings();
    const auto infs = d->view->allItems();

    for (const CamItemInfo& info : infs)
    {
        if (selected.contains(info.url()))
        {
            qint64 size = info.size;

            if (size < 0) // -1 if size is not provided by camera
            {
                continue;
            }

            fSizeBytes += size;

            if (info.mime == QLatin1String("image/jpeg"))
            {
                if      (settings.convertJpeg)
                {
                    // Estimated size is around 5 x original size when JPEG=>PNG.

                    dSizeBytes += size * 5;
                }
                else if (settings.autoRotate)
                {
                    // We need a double size to perform rotation.

                    dSizeBytes += size * 2;
                }
                else
                {
                    // Real file size is added.

                    dSizeBytes += size;
                }
            }

#ifdef HAVE_JXL

            else if (settings.convertDng && info.mime == QLatin1String("image/x-raw"))
            {
                // Estimated size is around 2 x original size when RAW=>DNG.

                dSizeBytes += size * 2;
            }

#endif

            else
            {
                dSizeBytes += size;
            }

        }
    }
}

} // namespace Digikam
