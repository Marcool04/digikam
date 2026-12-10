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
 * SPDX-FileCopyrightText: 2006      by Stephan Kulow <coolo at kde dot org>
 * SPDX-FileCopyrightText: 2015      by Mohamed_Anwer <m_dot_anwer at gmx dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "cameracontroller_p.h"

namespace Digikam
{

void CameraController::executeCommand(CameraCommand* const cmd)
{
    if (!cmd)
    {
        return;
    }

    switch (cmd->action)
    {
        case (CameraCommand::cam_connect):
        {
            sendLogMsg(i18n("Connecting to camera..."));

            bool result = d->camera->doConnect();

            Q_EMIT signalConnected(result);

            if (result)
            {
                d->camera->printSupportedFeatures();
                sendLogMsg(i18n("Connection established."));
            }
            else
            {
                sendLogMsg(i18n("Connection failed."));
            }

            break;
        }

        case (CameraCommand::cam_cameraInformation):
        {
            QString summary, manual, about;

            d->camera->cameraSummary(summary);
            d->camera->cameraManual(manual);
            d->camera->cameraAbout(about);

            Q_EMIT signalCameraInformation(summary, manual, about);

            break;
        }

        case (CameraCommand::cam_freeSpace):
        {
            qint64 bytesSize  = 0;
            qint64 bytesAvail = 0;

            if (!d->camera->getFreeSpace(bytesSize, bytesAvail))
            {
                sendLogMsg(i18n("Failed to get free space from camera"),
                           DHistoryView::ErrorEntry);
            }

            Q_EMIT signalFreeSpace(bytesSize, bytesAvail);

            break;
        }

        case (CameraCommand::cam_preview):
        {
            QImage preview;

            if (!d->camera->getPreview(preview))
            {
                sendLogMsg(i18n("Failed to get preview from camera"),
                           DHistoryView::ErrorEntry);
            }

            Q_EMIT signalPreview(preview);

            break;
        }

        case (CameraCommand::cam_capture):
        {
            CamItemInfo itemInfo;

            if (!d->camera->capture(itemInfo))
            {
                sendLogMsg(i18n("Failed to process capture from camera"),
                           DHistoryView::ErrorEntry);
            }

            Q_EMIT signalUploaded(itemInfo);

            break;
        }

        case (CameraCommand::cam_listfolders):
        {
            QString folder = cmd->map[QLatin1String("folder")].toString();

            if (!d->camera->getFolders(folder))
            {
                sendLogMsg(xi18n("Failed to list folder <filename>%1</filename>", folder),
                           DHistoryView::ErrorEntry);
            }

            break;
        }

        case (CameraCommand::cam_listfiles):
        {
            QString folder   = cmd->map[QLatin1String("folder")].toString();
            bool useMetadata = cmd->map[QLatin1String("useMetadata")].toBool();

            CamItemInfoList itemsList;

            if (!d->camera->getItemsInfoList(folder, useMetadata, itemsList))
            {
                sendLogMsg(xi18n("Failed to list files in <filename>%1</filename>", folder),
                           DHistoryView::ErrorEntry);
            }

            // TODO would it be okay to pass this to the ImportItemModel and let it filter it for us?

            for (CamItemInfoList::iterator it = itemsList.begin() ; it != itemsList.end() ; )
            {
                const CamItemInfo& info = (*it);

                if (info.mime.isEmpty())
                {
                    it = itemsList.erase(it);

                    continue;
                }

                ++it;
            }

            Q_EMIT signalFileList(itemsList);

            break;
        }

        case (CameraCommand::cam_thumbsinfo):
        {
            QList<QVariant> list = cmd->map[QLatin1String("list")].toList();
            int thumbSize        = cmd->map[QLatin1String("thumbSize")].toInt();

            for (QList<QVariant>::const_iterator it = list.constBegin() ; it != list.constEnd() ; ++it)
            {
                if (d->canceled)
                {
                    break;
                }

                QString folder = (*it).toStringList().at(0);
                QString file   = (*it).toStringList().at(1);

                CamItemInfo info;
                info.folder    = folder;
                info.name      = file;
                QImage thumbnail;

                if (d->camera->getThumbnail(folder, file, thumbnail))
                {
                    thumbnail  = thumbnail.scaled(thumbSize, thumbSize, Qt::KeepAspectRatio,
                                                                        Qt::SmoothTransformation);
                    Q_EMIT signalThumbInfo(folder, file, info, thumbnail);
                }
                else
                {
                    sendLogMsg(xi18n("Failed to get thumbnail for <filename>%1</filename>", file),
                               DHistoryView::ErrorEntry, folder, file);
                    Q_EMIT signalThumbInfoFailed(folder, file, info);
                }
            }

            break;
        }

        case (CameraCommand::cam_metadata):
        {
            QString folder = cmd->map[QLatin1String("folder")].toString();
            QString file   = cmd->map[QLatin1String("file")].toString();

            QScopedPointer<DMetadata> meta(new DMetadata);

            if (!d->camera->getMetadata(folder, file, *meta))
            {
                sendLogMsg(xi18n("Failed to get Metadata for <filename>%1</filename>", file),
                           DHistoryView::ErrorEntry, folder, file);
            }

            Q_EMIT signalMetadata(folder, file, meta->data());

            break;
        }

        case (CameraCommand::cam_download):
        {
            QString   folder         = cmd->map[QLatin1String("folder")].toString();
            QString   file           = cmd->map[QLatin1String("file")].toString();
            QString   mime           = cmd->map[QLatin1String("mime")].toString();
            QString   dest           = cmd->map[QLatin1String("dest")].toString();
            bool      documentName   = cmd->map[QLatin1String("documentName")].toBool();
            bool      fixDateTime    = cmd->map[QLatin1String("fixDateTime")].toBool();
            QDateTime newDateTime    = cmd->map[QLatin1String("newDateTime")].toDateTime();
            QString   templateTitle  = cmd->map[QLatin1String("template")].toString();
            bool      convertJpeg    = cmd->map[QLatin1String("convertJpeg")].toBool();
            QString   losslessFormat = cmd->map[QLatin1String("losslessFormat")].toString();

#ifdef HAVE_JXL

            bool      convertDng     = cmd->map[QLatin1String("convertDng")].toBool();
            bool      backupRaw      = cmd->map[QLatin1String("backupRaw")].toBool();
            bool      compressDng    = cmd->map[QLatin1String("compressDng")].toBool();
            int       previewMode    = cmd->map[QLatin1String("previewMode")].toInt();

#endif

            QString   script         = cmd->map[QLatin1String("script")].toString();
            int       pickLabel      = cmd->map[QLatin1String("pickLabel")].toInt();
            int       colorLabel     = cmd->map[QLatin1String("colorLabel")].toInt();
            int       rating         = cmd->map[QLatin1String("rating")].toInt();

            // download to a temp file

            Q_EMIT signalDownloaded(folder, file, QString(), CamItemInfo::DownloadStarted);

            const QString tempTemplate(QLatin1String("%1Camera-XXXXXX.digikamtempfile.%2"));
            SafeTemporaryFile* const temp = new SafeTemporaryFile(tempTemplate.arg(dest).arg(file));
            temp->setAutoRemove(false);
            temp->open();
            QString tempFile              = temp->safeFilePath();
            delete temp;

            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Downloading: " << file << " using " << tempFile;

            bool result = d->camera->downloadItem(folder, file, tempFile);

            if      (!result || d->canceled)
            {
                QFile::remove(tempFile);

                sendLogMsg(xi18n("Failed to download <filename>%1</filename>", file),
                           DHistoryView::ErrorEntry, folder, file);

                Q_EMIT signalDownloaded(folder, file, QString(), CamItemInfo::DownloadFailed);

                break;
            }
            else if (mime == QLatin1String("image/jpeg"))
            {
                // Possible modification operations. Only apply it to JPEG for the moment.

                qCDebug(DIGIKAM_IMPORTUI_LOG) << "Set metadata from: " << file << " using " << tempFile;

                QScopedPointer<DMetadata> metadata(new DMetadata(tempFile));
                bool applyChanges = false;

                if (documentName)
                {
                    metadata->setExifTagString("Exif.Image.DocumentName", file);
                    applyChanges = true;
                }

                if (fixDateTime)
                {
                    metadata->setImageDateTime(newDateTime, true);
                    applyChanges = true;
                }

                // TODO: Set image tags using DMetadata.

                if (colorLabel > NoColorLabel)
                {
                    metadata->setItemColorLabel(colorLabel);
                    applyChanges = true;
                }

                if (pickLabel > NoPickLabel)
                {
                    metadata->setItemPickLabel(pickLabel);
                    applyChanges = true;
                }

                if (rating > RatingMin)
                {
                    metadata->setItemRating(rating);
                    applyChanges = true;
                }

                if (!templateTitle.isEmpty())
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Metadata template title:" << templateTitle;

                    if (templateTitle == Template::removeTemplateTitle())
                    {
                        metadata->removeMetadataTemplate();
                        applyChanges = true;
                    }
                    else
                    {
                        Template t = metadata->getMetadataTemplate();
                        t.merge(TemplateManager::defaultManager()->findByTitle(templateTitle));

                        metadata->setMetadataTemplate(t);
                        applyChanges = true;
                    }
                }

                if (applyChanges)
                {
                    metadata->applyChanges();
                }

                // Convert JPEG file to lossless format if wanted,
                // and move converted image to destination.

                if (convertJpeg)
                {
                    // When converting a file, we need to set the new format extension..

                    QFileInfo convInfo(file);
                    QString convFile               = convInfo.completeBaseName() +
                                                     QLatin1Char('.') + losslessFormat.toLower();
                    SafeTemporaryFile* const temp2 = new SafeTemporaryFile(tempTemplate.arg(dest).arg(convFile));
                    temp2->setAutoRemove(false);
                    temp2->open();
                    convFile                       = temp2->safeFilePath();
                    delete temp2;

                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Convert to LossLess: " << file;

                    if (!JPEGUtils::jpegConvert(tempFile, convFile, file, losslessFormat))
                    {
                        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Convert failed to JPEG!";

                        // convert failed. delete the temp file

                        QFile::remove(convFile);

                        sendLogMsg(xi18n("Failed to convert file <filename>%1</filename> to JPEG", file),
                                   DHistoryView::ErrorEntry, folder, file);
                    }
                    else
                    {
                        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Done, removing the temp file: " << tempFile;

                        // Else remove only the first temp file.

                        QFile::remove(tempFile);
                        tempFile = convFile;
                    }
                }
            }

#ifdef HAVE_JXL

            else if (convertDng && (mime == QLatin1String("image/x-raw")))
            {
                qCDebug(DIGIKAM_IMPORTUI_LOG) << "Convert to DNG: " << file;

                QFileInfo dngInfo(file);

                if  (dngInfo.suffix().toUpper() != QLatin1String("DNG"))
                {
                    QString dngFile                = dngInfo.completeBaseName() + QLatin1String(".dng");
                    SafeTemporaryFile* const temp3 = new SafeTemporaryFile(tempTemplate.arg(dest).arg(dngFile));
                    temp3->setAutoRemove(false);
                    temp3->open();
                    dngFile                        = temp3->safeFilePath();
                    delete temp3;

                    DNGWriter dngWriter;

                    dngWriter.setInputFile(tempFile);
                    dngWriter.setOutputFile(dngFile);
                    dngWriter.setBackupOriginalRawFile(backupRaw);
                    dngWriter.setCompressLossLess(compressDng);
                    dngWriter.setPreviewMode(previewMode);

                    if (dngWriter.convert() != DNGWriter::PROCESS_COMPLETE)
                    {
                        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Convert failed to DNG!";

                        // convert failed. delete the temp file

                        QFile::remove(dngFile);

                        sendLogMsg(xi18n("Failed to convert file <filename>%1</filename> to DNG", file),
                                   DHistoryView::ErrorEntry, folder, file);
                    }
                    else
                    {
                        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Done, removing the temp file: " << tempFile;

                        // Else remove only the first temp file.

                        QFile::remove(tempFile);
                        tempFile = dngFile;
                    }
                }
                else
                {
                    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Convert skipped to DNG";

                    sendLogMsg(xi18n("Skipped to convert file <filename>%1</filename> to DNG", file),
                               DHistoryView::WarningEntry, folder, file);
                }
            }

#endif
            // Run script

            if (!script.isEmpty())
            {
                qCDebug(DIGIKAM_IMPORTUI_LOG) << "Got a script, processing:" << script;

                QString s;

                if (QFileInfo::exists(script))
                {
                    QFile sFile(script);

                    if (!sFile.open(QIODevice::ReadOnly))
                    {
                        sendLogMsg(xi18n("Failed to open script for <filename>%1</filename>", file),
                                         DHistoryView::ErrorEntry,  folder, file);
                    }
                    else
                    {
                        s = QString::fromUtf8(sFile.readAll());
                    }
                }

                if (s.isEmpty())
                {
                    s = script;
                }

                if (s.indexOf(QLatin1Char('%')) > -1)
                {
                    // %filename must be replaced before %file

                    QFileInfo fileInfo(tempFile);
                    s.replace(QLatin1String("%orgfilename"), file,                Qt::CaseSensitive);
                    s.replace(QLatin1String("%filename"),    fileInfo.fileName(), Qt::CaseSensitive);
                    s.replace(QLatin1String("%orgpath"),     folder,              Qt::CaseSensitive);
                    s.replace(QLatin1String("%path"),        fileInfo.path(),     Qt::CaseSensitive);
                    s.replace(QLatin1String("%file"),        tempFile,            Qt::CaseSensitive);
                }
                else
                {
                    if      (s.endsWith(QLatin1String("\r\n")))
                    {
                        s.chop(2);
                    }
                    else if (s.endsWith(QLatin1String("\n")))
                    {
                        s.chop(1);
                    }

                    s.append(QLatin1String(" \"") + tempFile + QLatin1String("\""));
                }

                // Start the process

                QProcess process;
                process.setProcessChannelMode(QProcess::SeparateChannels);
                process.setProcessEnvironment(adjustedEnvironmentForBundle());

#ifdef Q_OS_WIN

                QString dir                   = QDir::temp().path();
                SafeTemporaryFile* const temp = new SafeTemporaryFile(dir + QLatin1String("/ImportScript-XXXXXX.cmd"));
                temp->setAutoRemove(false);
                temp->open();
                QString scriptPath            = temp->safeFilePath();

                // Crash fix: a QTemporaryFile is not properly closed until its destructor is called.

                delete temp;

                QFile tempFile(scriptPath);

                if (tempFile.open(QIODevice::WriteOnly))
                {
                    tempFile.write(s.toUtf8());
                    tempFile.close();
                }

                process.start(QLatin1String("cmd.exe"), QStringList() << QLatin1String("/C") << scriptPath);

#else

                process.start(QLatin1String("/bin/bash"), QStringList() << QLatin1String("-c") << s);

#endif
                if (!process.waitForFinished(60000))
                {
                    sendLogMsg(xi18n("Timeout from script for <filename>%1</filename>", file),
                                     DHistoryView::ErrorEntry,  folder, file);
                    process.kill();
                }

                if (process.exitCode() != 0)
                {
                    sendLogMsg(xi18n("Failed to run script for <filename>%1</filename>", file),
                                     DHistoryView::ErrorEntry,  folder, file);
                }

                qCDebug(DIGIKAM_IMPORTUI_LOG) << "stdout" << process.readAllStandardOutput();
                qCDebug(DIGIKAM_IMPORTUI_LOG) << "stderr" << process.readAllStandardError();

#ifdef Q_OS_WIN

                tempFile.remove();

#endif

            }

            Q_EMIT signalDownloaded(folder, file, tempFile, CamItemInfo::DownloadedYes);

            break;
        }

        case (CameraCommand::cam_upload):
        {
            QString folder = cmd->map[QLatin1String("destFolder")].toString();

            // We will using the same source file name to create the dest file
            // name in camera.

            QString file   = cmd->map[QLatin1String("destFile")].toString();

            // The source file path to download in camera.

            QString src    = cmd->map[QLatin1String("srcFilePath")].toString();

            CamItemInfo itemsInfo;

            bool result    = d->camera->uploadItem(folder, file, src, itemsInfo);

            if (result)
            {
                Q_EMIT signalUploaded(itemsInfo);
            }
            else
            {
                Q_EMIT signalInternalUploadFailed(folder, file, src);
            }

            break;
        }

        case (CameraCommand::cam_delete):
        {
            QString folder = cmd->map[QLatin1String("folder")].toString();
            QString file   = cmd->map[QLatin1String("file")].toString();
            bool result    = d->camera->deleteItem(folder, file);

            if (result)
            {
                Q_EMIT signalDeleted(folder, file, true);
            }
            else
            {
                Q_EMIT signalInternalDeleteFailed(folder, file);
            }

            break;
        }

        case (CameraCommand::cam_lock):
        {
            QString folder = cmd->map[QLatin1String("folder")].toString();
            QString file   = cmd->map[QLatin1String("file")].toString();
            bool    lock   = cmd->map[QLatin1String("lock")].toBool();
            bool result    = d->camera->setLockItem(folder, file, lock);

            if (result)
            {
                Q_EMIT signalLocked(folder, file, true);
            }
            else
            {
                Q_EMIT signalInternalLockFailed(folder, file);
            }

            break;
        }

        default:
        {
            qCWarning(DIGIKAM_IMPORTUI_LOG) << " unknown action specified";
            break;
        }
    }
}

} // namespace Digikam
