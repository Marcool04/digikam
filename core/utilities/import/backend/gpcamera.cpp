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

bool GPStatus::cancel = false;

// ---------------------------------------------------------------------------

GPCamera::GPCamera(const QString& title, const QString& model,
                   const QString& port, const QString& path)
    : DKCamera(title, model, port, path),
      d       (new Private)
{
}

GPCamera::~GPCamera()
{

#ifdef HAVE_GPHOTO2

    if (d->status)
    {
        gp_context_unref(d->status->context);
        d->status = nullptr;
    }

    if (d->camera)
    {
        gp_camera_unref(d->camera);
        d->camera = nullptr;
    }

#endif // HAVE_GPHOTO2

    delete d;
}

DKCamera::CameraDriverType GPCamera::cameraDriverType()
{
    return DKCamera::GPhotoDriver;
}

QByteArray GPCamera::cameraMD5ID()
{
    QByteArray md5data;

#ifdef HAVE_GPHOTO2

    QString    camData;

    // We don't use camera title from digiKam settings panel to compute MD5 fingerprint,
    // because it can be changed by users between session.

    camData.append(model());

    // TODO is it really necessary to have a path here? I think model+filename+size+ctime should be enough to give unique fingerprint
    // while still allowing you to move files around in the camera if needed

    camData.append(path());
    QCryptographicHash md5(QCryptographicHash::Md5);
    md5.addData(camData.toUtf8());
    md5data = md5.result().toHex();

#endif // HAVE_GPHOTO2

    return md5data;
}

void GPCamera::cancel()
{

#ifdef HAVE_GPHOTO2

/*
    TODO what to do on cancel, if there's nothing to cancel?

    if (!d->status)
    {
        return;
    }
*/

    d->status->cancel = true;

#endif // HAVE_GPHOTO2

}

// -- Static methods ---------------------------------------------------------------------

void GPCamera::printGphotoErrorDescription(int errorCode)
{

#ifdef HAVE_GPHOTO2

    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Libgphoto2 error: " << gp_result_as_string(errorCode)
                          << " (" << errorCode << ")";

#else

    Q_UNUSED(errorCode);

#endif // HAVE_GPHOTO2

}

} // namespace Digikam

#include "moc_gpcamera.cpp"
