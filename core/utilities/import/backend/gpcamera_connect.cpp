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

bool GPCamera::doConnect()
{

#ifdef HAVE_GPHOTO2

    int errorCode;

    // -- first step - setup the camera --------------------

    if (d->camera)
    {
        gp_camera_unref(d->camera);
        d->camera = nullptr;
    }

    CameraAbilitiesList* abilList = nullptr;
    GPPortInfoList*      infoList = nullptr;
    GPPortInfo           info;

    gp_camera_new(&d->camera);

    delete d->status;
    d->status = nullptr;
    d->status = new GPStatus();

    gp_abilities_list_new(&abilList);
    gp_abilities_list_load(abilList, d->status->context);
    gp_port_info_list_new(&infoList);
    gp_port_info_list_load(infoList);

    int modelNum = gp_abilities_list_lookup_model(abilList, model().toLatin1().constData());
    int portNum  = gp_port_info_list_lookup_path(infoList, port().toLatin1().constData());

    gp_abilities_list_get_abilities(abilList, modelNum, &d->cameraAbilities);

    errorCode    = gp_camera_set_abilities(d->camera, d->cameraAbilities);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to set camera Abilities!";
        printGphotoErrorDescription(errorCode);
        gp_camera_unref(d->camera);
        d->camera = nullptr;
        gp_abilities_list_free(abilList);
        gp_port_info_list_free(infoList);

        return false;
    }

    if (m_model != QLatin1String("Directory Browse"))
    {
        gp_port_info_list_get_info(infoList, portNum, &info);
        errorCode = gp_camera_set_port_info(d->camera, info);

        if (errorCode != GP_OK)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to set camera port!";
            printGphotoErrorDescription(errorCode);
            gp_camera_unref(d->camera);
            d->camera = nullptr;
            gp_abilities_list_free(abilList);
            gp_port_info_list_free(infoList);

            return false;
        }
    }

    gp_abilities_list_free(abilList);
    gp_port_info_list_free(infoList);

    if (d->cameraAbilities.file_operations &
        GP_FILE_OPERATION_PREVIEW)
    {
        m_thumbnailSupport = true;
    }

    if (d->cameraAbilities.file_operations &
        GP_FILE_OPERATION_DELETE)
    {
        m_deleteSupport = true;
    }

    if (d->cameraAbilities.folder_operations &
        GP_FOLDER_OPERATION_PUT_FILE)
    {
        m_uploadSupport = true;
    }

    if (d->cameraAbilities.folder_operations &
        GP_FOLDER_OPERATION_MAKE_DIR)
    {
        m_mkDirSupport = true;
    }

    if (d->cameraAbilities.folder_operations &
        GP_FOLDER_OPERATION_REMOVE_DIR)
    {
        m_delDirSupport = true;
    }

    if (d->cameraAbilities.operations &
        GP_OPERATION_CAPTURE_IMAGE)
    {
        m_captureImageSupport = true;
    }

    if (d->cameraAbilities.operations &
        GP_OPERATION_CAPTURE_PREVIEW)
    {
        m_captureImagePreviewSupport = true;
    }

    // -- Try and initialize the camera to see if its connected -----------------

    errorCode = gp_camera_init(d->camera, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to initialize camera!";
        printGphotoErrorDescription(errorCode);
        gp_camera_unref(d->camera);
        d->camera = nullptr;

        return false;
    }

    d->cameraInitialized = true;

    return true;

#else

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::cameraSummary(QString& summary)
{

#ifdef HAVE_GPHOTO2

    int        errorCode;
    CameraText sum;

    d->status->cancel = false;
    errorCode         = gp_camera_get_summary(d->camera, &sum, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get camera summary!";
        printGphotoErrorDescription(errorCode);

        return false;
    }

    // we do not expect title/model/etc. to contain newlines,
    // so we just escape HTML characters

    summary =  i18nc("@info List of device properties",
                     "Title: \"%1\"<br>"
                     "Model: \"%2\"<br>"
                     "Port: \"%3\"<br>"
                     "Path: \"%4\"<br><br>",
                     title(), model(), port(), path());

    summary += i18nc("@info List of supported device operations",
                     "Thumbnails: \"%1\"<br>"
                     "Capture image: \"%2\"<br>"
                     "Delete items: \"%3\"<br>"
                     "Upload items: \"%4\"<br>"
                     "Create directories: \"%5\"<br>"
                     "Delete Directories: \"%6\"<br><br>",
                     thumbnailSupport()    ? i18nc("@info: gphoto backend feature", "yes") : i18nc("@info: gphoto backend feature", "no"),
                     captureImageSupport() ? i18nc("@info: gphoto backend feature", "yes") : i18nc("@info: gphoto backend feature", "no"),
                     deleteSupport()       ? i18nc("@info: gphoto backend feature", "yes") : i18nc("@info: gphoto backend feature", "no"),
                     uploadSupport()       ? i18nc("@info: gphoto backend feature", "yes") : i18nc("@info: gphoto backend feature", "no"),
                     mkDirSupport()        ? i18nc("@info: gphoto backend feature", "yes") : i18nc("@info: gphoto backend feature", "no"),
                     delDirSupport()       ? i18nc("@info: gphoto backend feature", "yes") : i18nc("@info: gphoto backend feature", "no"));

    // here we need to make sure whitespace and newlines
    // are converted to HTML properly

    summary.append(Qt::convertFromPlainText(QString::fromLocal8Bit(sum.text), Qt::WhiteSpacePre));

    return true;

#else

    Q_UNUSED(summary);

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::cameraManual(QString& manual)
{

#ifdef HAVE_GPHOTO2

    int        errorCode;
    CameraText man;

    d->status->cancel = false;
    errorCode         = gp_camera_get_manual(d->camera, &man, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get camera manual!";
        printGphotoErrorDescription(errorCode);

        return false;
    }

    // I guess manual is plain text and not HTML?
    // Can't test it. (Michael G. Hansen)

    manual = Qt::convertFromPlainText(QString::fromLocal8Bit(man.text), Qt::WhiteSpacePre);

    return true;

#else

    Q_UNUSED(manual);

    return false;

#endif // HAVE_GPHOTO2

}

bool GPCamera::cameraAbout(QString& about)
{

#ifdef HAVE_GPHOTO2

    int        errorCode;
    CameraText abt;

    d->status->cancel = false;
    errorCode         = gp_camera_get_about(d->camera, &abt, d->status->context);

    if (errorCode != GP_OK)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get information about camera!";
        printGphotoErrorDescription(errorCode);

        return false;
    }

    // here we need to make sure whitespace and newlines
    // are converted to HTML properly

    about = Qt::convertFromPlainText(QString::fromLocal8Bit(abt.text), Qt::WhiteSpacePre);
    about.append(QString::fromUtf8("<br><br>To report problems about this driver, please contact "
                 "the gphoto2 team at:<br><br>http://gphoto.org/bugs"));      // krazy:exclude=insecurenet

    return true;

#else

    Q_UNUSED(about);

    return false;

#endif // HAVE_GPHOTO2

}

} // namespace Digikam
