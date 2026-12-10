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

void GPCamera::getSupportedCameras(int& count, QStringList& clist)
{

#ifdef HAVE_GPHOTO2

    clist.clear();
    count                         = 0;

    CameraAbilities      abil;
    CameraAbilitiesList* abilList = nullptr;
    GPContext*           context  = nullptr;
    context                       = gp_context_new();

    gp_abilities_list_new(&abilList);
    gp_abilities_list_load(abilList, context);

    count                         = gp_abilities_list_count(abilList);

    if (count < 0)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get list of cameras!";
        printGphotoErrorDescription(count);
        gp_context_unref(context);

        return;
    }
    else
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Number of cameras supported:" << count;

        for (int i = 0 ; i < count ; ++i)
        {
            gp_abilities_list_get_abilities(abilList, i, &abil);
            const char* cname = abil.model;
            clist.append(QString::fromLocal8Bit(cname));
        }
    }

    gp_abilities_list_free(abilList);
    gp_context_unref(context);

#else

    Q_UNUSED(count);
    Q_UNUSED(clist);
    qCDebug(DIGIKAM_IMPORTUI_LOG) << "GPCamera::getSupportedCamerasNumber(): function not available!";

#endif // HAVE_GPHOTO2

}

void GPCamera::getSupportedPorts(QStringList& plist)
{

#ifdef HAVE_GPHOTO2

    GPPortInfoList* list = nullptr;
    GPPortInfo      info;

    plist.clear();

    gp_port_info_list_new(&list);
    gp_port_info_list_load(list);

    int numPorts = gp_port_info_list_count(list);

    if (numPorts < 0)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get list of ports!";
        printGphotoErrorDescription(numPorts);
        gp_port_info_list_free(list);

        return;
    }
    else
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Number of ports supported:" << numPorts;

        for (int i = 0 ; i < numPorts ; ++i)
        {
            gp_port_info_list_get_info(list, i, &info);

#   ifdef HAVE_GPHOTO25

            char* xpath = nullptr;
            gp_port_info_get_name (info, &xpath);
            plist.append(QString::fromUtf8(xpath));

#   else

            plist.append(QString::fromUtf8(info.path));

#   endif

        }
    }

    gp_port_info_list_free(list);

#else

    Q_UNUSED(plist);
    qCDebug(DIGIKAM_IMPORTUI_LOG) << "GPCamera::getSupportedPorts(): function not available!";

#endif // HAVE_GPHOTO2

}

void GPCamera::getCameraSupportedPorts(const QString& model, QStringList& plist)
{

#ifdef HAVE_GPHOTO2

    int i                         = 0;
    plist.clear();

    CameraAbilities      abilities;
    CameraAbilitiesList* abilList = nullptr;
    GPContext*           context  = nullptr;
    context                       = gp_context_new();

    gp_abilities_list_new(&abilList);
    gp_abilities_list_load(abilList, context);
    i = gp_abilities_list_lookup_model(abilList, model.toLocal8Bit().data());
    gp_abilities_list_get_abilities(abilList, i, &abilities);
    gp_abilities_list_free(abilList);

    if (abilities.port & GP_PORT_SERIAL)
    {
        plist.append(QLatin1String("serial"));
    }

    if (abilities.port & GP_PORT_PTPIP)
    {
        plist.append(QLatin1String("ptpip"));
    }

    if (abilities.port & GP_PORT_IP)
    {
        plist.append(QLatin1String("ip"));
    }

    if (abilities.port & GP_PORT_USB)
    {
        plist.append(QLatin1String("usb"));
    }

    gp_context_unref(context);

#else

    Q_UNUSED(model);
    Q_UNUSED(plist);
    qCDebug(DIGIKAM_IMPORTUI_LOG) << "GPCamera::getCameraSupportedPorts(): function not available!";

#endif // HAVE_GPHOTO2

}

int GPCamera::autoDetect(QString& model, QString& port)
{

#ifdef HAVE_GPHOTO2

    CameraList*          camList   = nullptr;
    CameraAbilitiesList* abilList  = nullptr;
    GPPortInfoList*      infoList  = nullptr;
    const char*          camModel_ = nullptr, *camPort_ = nullptr;
    GPContext*           context   = nullptr;
    context                        = gp_context_new();

    gp_list_new(&camList);

    gp_abilities_list_new(&abilList);
    gp_abilities_list_load(abilList, context);
    gp_port_info_list_new(&infoList);
    gp_port_info_list_load(infoList);
    gp_abilities_list_detect(abilList, infoList, camList, context);
    gp_abilities_list_free(abilList);
    gp_port_info_list_free(infoList);

    gp_context_unref(context);

    int count = gp_list_count(camList);

    if (count <= 0)
    {
        qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to autodetect camera!";
        printGphotoErrorDescription(count);
        gp_list_free(camList);

        return -1;
    }

    camModel_ = nullptr;
    camPort_  = nullptr;

    for (int i = 0 ; i < count ; ++i)
    {
        if (gp_list_get_name(camList, i, &camModel_) != GP_OK)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to autodetect camera!";
            gp_list_free(camList);

            return -1;
        }

        if (gp_list_get_value(camList, i, &camPort_) != GP_OK)
        {
            qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to autodetect camera!";
            gp_list_free(camList);

            return -1;
        }

        if (camModel_ && camPort_)
        {
            model = QLatin1String(camModel_);
            port  = QLatin1String(camPort_);
            gp_list_free(camList);

            return 0;
        }
    }

    qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to autodetect camera!";
    gp_list_free(camList);

#else

    Q_UNUSED(model);
    Q_UNUSED(port);
    qCDebug(DIGIKAM_IMPORTUI_LOG) << "GPCamera::autoDetect(): function not available!";

#endif // HAVE_GPHOTO2

    return -1;
}

bool GPCamera::findConnectedUsbCamera(int vendorId, int productId, QString& model, QString& port)
{

#ifdef HAVE_GPHOTO2

    CameraAbilitiesList* abilList = nullptr;
    GPPortInfoList*      list     = nullptr;
    GPContext*           context  = nullptr;
    CameraList*          camList  = nullptr;
    bool                 success  = false;

    // get name and port of detected camera

    const char* model_str         = nullptr;
    const char* port_str          = nullptr;
    context                       = gp_context_new();

    // get list of all ports

    gp_port_info_list_new(&list);
    gp_port_info_list_load(list);

    gp_abilities_list_new(&abilList);

    // get list of all supported cameras

    gp_abilities_list_load(abilList, context);

    // autodetect all cameras, then match the list to the passed in USB ids

    gp_list_new (&camList);
    gp_abilities_list_detect(abilList, list, camList, context);
    gp_context_unref(context);

    int count = gp_list_count(camList);
    int cnt   = 0;

    for (int i = 0 ; i < count ; ++i)
    {
        const char* xmodel = nullptr;
        gp_list_get_name(camList, i, &xmodel);
        int modelId        = gp_abilities_list_lookup_model (abilList, xmodel);
        CameraAbilities ab;
        gp_abilities_list_get_abilities(abilList, modelId, &ab);

        if (ab.port != GP_PORT_USB)
        {
            continue;
        }

        /*
         * KDE framework provides us USB Vendor and Product, but we might just
         * have covered this via a class match. Check class matched
         * cameras also for matchingo USB vendor/product id
         */

        if (ab.usb_vendor == 0)
        {
            int ret;
            GPPortInfo info;
            const char* xport = nullptr;
            GPPort* gpport    = nullptr;

            // get the port path so we only look at this bus position.

            gp_list_get_value(camList, i, &xport);
            ret = gp_port_info_list_lookup_path (list, xport);

            if (ret < GP_OK) // should not happen.
            {
                continue;
            }

            // get the lowlevel port info  for the path.

            gp_port_info_list_get_info(list, ret, &info);

            // open lowlevel driver interface briefly to search.

            gp_port_new(&gpport);
            gp_port_set_info(gpport, info);

            /*
             * And now call into the lowlevel usb driver to see if the bus position
             * has that specific vendor/product id
             */

            if (gp_port_usb_find_device(gpport, vendorId, productId) == GP_OK)
            {
                ab.usb_vendor  = vendorId;
                ab.usb_product = productId;
            }

            gp_port_free (gpport);
        }

        if (ab.usb_vendor != vendorId)
        {
            continue;
        }

        if (ab.usb_product != productId)
        {
            continue;
        }

        // keep it, and continue iterating, in case we find another one.

        gp_list_get_name (camList, i, &model_str);
        gp_list_get_value(camList, i, &port_str);

        cnt++;
    }

    gp_port_info_list_free(list);
    gp_abilities_list_free(abilList);

    if (cnt > 0)
    {
       if (cnt > 1)
       {
          qCWarning(DIGIKAM_IMPORTUI_LOG) << "More than one camera detected on port " << port
                                          << ". Due to restrictions in the GPhoto2 API, "
                                          << "only the first camera is used.";
       }

       model   = QLatin1String(model_str);
       port    = QLatin1String(port_str);
       success = true;
    }
    else
    {
       qCDebug(DIGIKAM_IMPORTUI_LOG) << "Failed to get information for the listed camera";
    }

    gp_list_free(camList);

    return success;

#else

    Q_UNUSED(vendorId);
    Q_UNUSED(productId);
    Q_UNUSED(model);
    Q_UNUSED(port);
    qCDebug(DIGIKAM_IMPORTUI_LOG) << "GPCamera::findConnectedUsbCamera(): function not available!";

    return false;

#endif // HAVE_GPHOTO2

}

} // namespace Digikam
