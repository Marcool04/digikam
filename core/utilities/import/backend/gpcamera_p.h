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

#include "gpcamera.h"

// C ANSI includes

extern "C"
{
#ifndef Q_CC_MSVC
#   include <unistd.h>
#   include <utime.h>
#else
#   include <sys/utime.h>
#endif
}

// C++ includes

#include <cstdio>
#include <iostream>

// Qt includes

#include <QString>
#include <QStringList>
#include <QImage>
#include <QPixmap>
#include <QFile>
#include <QScopedPointer>
#include <QDateTime>
#include <QTextDocument>
#include <QCryptographicHash>

// KDE includes

#include <klocalizedstring.h>

// Local includes

#include "digikam_debug.h"
#include "digikam_config.h"
#include "digikam_globals.h"
#include "dfileoperations.h"
#include "dmetadata.h"

//#define GPHOTO2_DEBUG 1

#ifdef HAVE_GPHOTO2

// LibGphoto2 includes

extern "C"
{
#include <gphoto2.h>
}

#endif // HAVE_GPHOTO2

namespace Digikam
{

class Q_DECL_HIDDEN GPStatus
{
public:

    GPStatus()
    {

#ifdef HAVE_GPHOTO2

        cancel  = false;
        context = gp_context_new();
        gp_context_set_cancel_func(context, cancel_func, nullptr);

#   ifdef GPHOTO2_DEBUG

        gp_context_set_progress_funcs(context, start_func, update_func, stop_func, 0);
        gp_context_set_error_func(context, error_func, 0);
        gp_context_set_status_func(context, status_func, 0);

#   endif // GPHOTO2_DEBUG

#endif // HAVE_GPHOTO2

    }

    ~GPStatus()
    {

#ifdef HAVE_GPHOTO2

        gp_context_unref(context);
        cancel = false;

#endif // HAVE_GPHOTO2

    }

    static bool cancel;

#ifdef HAVE_GPHOTO2

    GPContext* context = nullptr;

    static GPContextFeedback cancel_func(GPContext*, void*)
    {
        return (cancel ? GP_CONTEXT_FEEDBACK_CANCEL
                       : GP_CONTEXT_FEEDBACK_OK);
    }

#   ifdef GPHOTO2_DEBUG

    static void error_func(GPContext*, const char* msg, void*)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "error:" << msg;
    }

    static void status_func(GPContext*, const char* msg, void*)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "status:" << msg;
    }

    static unsigned int start_func(GPContext*, float target, const char *text, void *data)
    {
        Q_UNUSED(data);
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "start:" << target << "- text:" << text;

        return 0;
    }

    static void update_func(GPContext*, unsigned int id, float target, void *data)
    {
        Q_UNUSED(data);
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "update:" << id << "- target:" << target;
    }

    static void stop_func(GPContext*, unsigned int id, void *data)
    {
        Q_UNUSED(data);
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "stop:" << id;
    }

#   endif // GPHOTO2_DEBUG

#endif // HAVE_GPHOTO2

private:

    // Disable
    GPStatus(const GPStatus&)            = delete;
    GPStatus& operator=(const GPStatus&) = delete;
};

// ---------------------------------------------------------------------------

class Q_DECL_HIDDEN GPCamera::Private
{

public:

    Private() = default;

#ifdef HAVE_GPHOTO2

    bool            cameraInitialized = false;

    Camera*         camera            = nullptr;

    CameraAbilities cameraAbilities;

    GPStatus*       status            = nullptr;

#endif // HAVE_GPHOTO2

};

} // namespace Digikam
