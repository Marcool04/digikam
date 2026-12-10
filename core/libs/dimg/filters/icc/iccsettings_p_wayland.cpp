/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2009-08-09
 * Description : wrapper to capture the monitor profile under Linux/Wayland.
 *
 * SPDX-FileCopyrightText: 2005-2026 by Gilles Caulier <caulier dot gilles at gmail dot com>
 * SPDX-FileCopyrightText: 2026 by Madhur Dhillon <madhurdhillon7 at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "iccsettings_p.h"

// C++ / POSIX & Qt includes

#include <QtGui/qtguiglobal.h>

#if defined(HAVE_WAYLAND) && defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN) && QT_CONFIG(wayland)
#   include <cerrno>
#   include <cstring>
#   include <poll.h>
#   include <QCoreApplication>
#   include <QElapsedTimer>
#   include <QMutex>
#   include <QMutexLocker>
#   include <wayland-client.h>
#endif

#ifdef HAVE_DBUS
#   include <QDBusArgument>
#   include <QDBusObjectPath>
#   include <QDBusReply>
#   include <QFile>
#   include <QMap>
#endif

/**
 * Architectural notes for Wayland monitor color management (B.K.O. #510795):
 *
 * Step 1 (current MR): Compositor-managed surfaces vs. colord fallback:
 *  1) When the Wayland compositor advertises `wp_color_manager_v1` in `wl_registry`,
 *     untagged Qt surfaces (`QMainWindow` / `QWidget`) are assumed sRGB by the compositor,
 *     which performs the final display conversion (from EDID parametric or calibrated
 *     descriptions). Fetching `icc_file` via the protocol and applying it in LittleCMS
 *     would cause double conversion and fails when no ICC file exists. Therefore digiKam
 *     exposes a compositor-managed state to `IccManager` and keeps display content sRGB-assumed
 *     (skipping monitor-ICC transforms).
 *  2) On Wayland compositors without `wp_color_manager_v1`, digiKam falls back to `colord`
 *     over system D-Bus (`org.freedesktop.ColorManager`, guarded by `HAVE_DBUS`, zero `libcolord`
 *     dependency) or to manual/configured settings.
 *
 * Step 2 (planned follow-up project, not in this MR): Full renderer takeover:
 *  - Isolate image/canvas rendering onto a dedicated native subsurface (`wl_subsurface`,
 *    comparable to Krita's `KRITA_USE_NATIVE_CANVAS_SURFACE` and `mpv` PR #17345 /
 *    commit 39c9d1acb), query `wp_color_management_surface_feedback_v1::get_preferred()`,
 *    support both parametric descriptions and ICC files in LittleCMS, and tag the subsurface
 *    with `wp_color_management_surface_v1::set_image_description()`.
 */

namespace Digikam
{

namespace
{

#if defined(HAVE_WAYLAND) && defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN) && QT_CONFIG(wayland)

QMutex s_waylandProtocolMutex;

constexpr int s_waylandTimeoutMs = 1500;

struct ScopedSyncCallback
{
    struct wl_callback* callback = nullptr;

    explicit ScopedSyncCallback(struct wl_callback* cb)
        : callback(cb)
    {
    }

    ~ScopedSyncCallback()
    {
        if (callback)
        {
            wl_callback_destroy(callback);
            callback = nullptr;
        }
    }

    Q_DISABLE_COPY_MOVE(ScopedSyncCallback)
};

struct WaylandRegistryProbeState
{
    struct wl_event_queue* queue           = nullptr;
    struct wl_display*     wrappedDisplay  = nullptr;
    struct wl_registry*    registry        = nullptr;
    bool                   hasColorManager = false;

    WaylandRegistryProbeState() = default;

    ~WaylandRegistryProbeState()
    {
        // Destroy every queue-bound proxy strictly before destroying the queue itself.

        if (registry)
        {
            wl_registry_destroy(registry);
            registry = nullptr;
        }

        if (wrappedDisplay)
        {
            wl_proxy_wrapper_destroy(wrappedDisplay);
            wrappedDisplay = nullptr;
        }

        if (queue)
        {
            wl_event_queue_destroy(queue);
            queue = nullptr;
        }
    }

    Q_DISABLE_COPY_MOVE(WaylandRegistryProbeState)
};

void syncCallbackDone(void* data, struct wl_callback* callback, uint32_t serial)
{
    Q_UNUSED(callback);
    Q_UNUSED(serial);
    auto* const done = static_cast<bool*>(data);
    *done            = true;
}

const struct wl_callback_listener s_syncListener =
{
    syncCallbackDone
};

bool flushWaylandDisplay(struct wl_display* const display,
                         int fd,
                         const QElapsedTimer& deadline,
                         int timeoutMs)
{
    while (true)
    {
        errno = 0;

        if (wl_display_flush(display) >= 0)
        {
            return true;
        }

        if (errno != EAGAIN)
        {
            return false;
        }

        const int remaining = timeoutMs - static_cast<int>(deadline.elapsed());

        if (remaining <= 0)
        {
            qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland: timed out flushing Wayland display requests";

            return false;
        }

        struct pollfd outPfd {};
        outPfd.fd     = fd;
        outPfd.events = POLLOUT;
        errno         = 0;
        const int ret = ::poll(&outPfd, 1, remaining);

        if (ret == 0)
        {
            qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland: timed out flushing Wayland display socket";

            return false;
        }

        if ((ret < 0) && (errno != EINTR))
        {
            return false;
        }
    }
}

template <typename Predicate>
bool dispatchQueueUntil(struct wl_display* const display,
                        struct wl_event_queue* const queue,
                        const QElapsedTimer& deadline,
                        int timeoutMs,
                        Predicate isDone)
{
    if (!display || !queue || (wl_display_get_error(display) != 0))
    {
        return false;
    }

    const int fd = wl_display_get_fd(display);

    if (fd < 0)
    {
        return false;
    }

    while (!isDone())
    {
        errno = 0;

        while (wl_display_prepare_read_queue(display, queue) != 0)
        {
            if (errno != EAGAIN)
            {
                return false;
            }

            if (wl_display_dispatch_queue_pending(display, queue) < 0)
            {
                return false;
            }

            if (isDone())
            {
                return true;
            }

            errno = 0;
        }

        // Thread holds an active prepare_read slot on `display`; every exit path from here
        // must call either wl_display_read_events() or wl_display_cancel_read().

        if (!flushWaylandDisplay(display, fd, deadline, timeoutMs))
        {
            wl_display_cancel_read(display);

            return false;
        }

        const int remaining = timeoutMs - static_cast<int>(deadline.elapsed());

        if (remaining <= 0)
        {
            wl_display_cancel_read(display);
            qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland: timed out waiting for compositor reply";

            return false;
        }

        struct pollfd inPfd {};
        inPfd.fd        = fd;
        inPfd.events    = POLLIN;
        errno           = 0;
        const int inRet = ::poll(&inPfd, 1, remaining);

        if (inRet == 0)
        {
            wl_display_cancel_read(display);
            qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland: timed out after" << timeoutMs
                                        << "ms waiting for color management events";

            return false;
        }

        if (inRet < 0)
        {
            wl_display_cancel_read(display);

            if (errno == EINTR)
            {
                continue;
            }

            return false;
        }

        if ((inPfd.revents & (POLLERR | POLLHUP | POLLNVAL)) && !(inPfd.revents & POLLIN))
        {
            wl_display_cancel_read(display);

            return false;
        }

        if (wl_display_read_events(display) < 0)
        {
            return false;
        }

        if (wl_display_dispatch_queue_pending(display, queue) < 0)
        {
            return false;
        }
    }

    return true;
}

void registryGlobal(void* data,
                    struct wl_registry* registry,
                    uint32_t name,
                    const char* interface,
                    uint32_t version)
{
    Q_UNUSED(registry);
    Q_UNUSED(name);
    Q_UNUSED(version);

    if (std::strcmp(interface, "wp_color_manager_v1") == 0)
    {
        auto* const state      = static_cast<WaylandRegistryProbeState*>(data);
        state->hasColorManager = true;
    }
}

void registryGlobalRemove(void* data, struct wl_registry* registry, uint32_t name)
{
    Q_UNUSED(data);
    Q_UNUSED(registry);
    Q_UNUSED(name);
}

const struct wl_registry_listener s_registryListener =
{
    registryGlobal,
    registryGlobalRemove
};

#endif // HAVE_WAYLAND && Q_OS_UNIX && !Q_OS_DARWIN && QT_CONFIG(wayland)

#ifdef HAVE_DBUS

QList<QDBusObjectPath> extractObjectPathList(const QVariant& variant)
{
    QList<QDBusObjectPath> paths;

    if (variant.canConvert<QDBusArgument>())
    {
        const QDBusArgument arg = variant.value<QDBusArgument>();

        if (arg.currentType() == QDBusArgument::ArrayType)
        {
            arg.beginArray();

            while (!arg.atEnd())
            {
                QDBusObjectPath path;
                arg >> path;

                if (!path.path().isEmpty())
                {
                    paths.append(path);
                }
            }

            arg.endArray();
        }
    }
    else if (variant.canConvert<QList<QDBusObjectPath>>())
    {
        paths = variant.value<QList<QDBusObjectPath>>();
    }

    return paths;
}

QMap<QString, QString> extractStringMap(const QVariant& variant)
{
    QMap<QString, QString> map;

    if (variant.canConvert<QDBusArgument>())
    {
        const QDBusArgument arg = variant.value<QDBusArgument>();

        if (arg.currentType() == QDBusArgument::MapType)
        {
            arg.beginMap();

            while (!arg.atEnd())
            {
                arg.beginMapEntry();
                QString key;
                QString val;
                arg >> key >> val;
                arg.endMapEntry();
                map.insert(key, val);
            }

            arg.endMap();
        }
    }

    return map;
}

int scoreColordDeviceMatch(QScreen* const screen, const QDBusInterface& deviceInterface)
{
    if (!screen)
    {
        return 0;
    }

    int score = 0;

    const QString screenName   = screen->name().trimmed();
    const QString screenModel  = screen->model().trimmed();
    const QString screenVendor = screen->manufacturer().trimmed();
    const QString screenSerial = screen->serialNumber().trimmed();

    const QMap<QString, QString> metadata = extractStringMap(deviceInterface.property("Metadata"));
    const QString xrandrName              = metadata.value(QLatin1String("XRANDR_name")).trimmed();
    const QString deviceId                = deviceInterface.property("DeviceId").toString();
    const QString model                   = deviceInterface.property("Model").toString().trimmed();
    const QString vendor                  = deviceInterface.property("Vendor").toString().trimmed();
    const QString serial                  = deviceInterface.property("Serial").toString().trimmed();

    if (!screenName.isEmpty() && (xrandrName.compare(screenName, Qt::CaseInsensitive) == 0))
    {
        score += 100;
    }
    else if (!screenName.isEmpty() && deviceId.contains(screenName, Qt::CaseInsensitive))
    {
        score += 50;
    }

    if (!screenSerial.isEmpty() && (serial.compare(screenSerial, Qt::CaseInsensitive) == 0))
    {
        score += 40;
    }

    if (!screenModel.isEmpty() && (model.compare(screenModel, Qt::CaseInsensitive) == 0))
    {
        score += 20;
    }

    if (!screenVendor.isEmpty() && (vendor.compare(screenVendor, Qt::CaseInsensitive) == 0))
    {
        score += 10;
    }

    return score;
}

bool profileFromWaylandColord(QScreen* const screen,
                              int screenNumber,
                              IccProfile& profile)
{
    qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): checking monitor profile for screen"
                              << screenNumber << (screen ? screen->name() : QString());

    QDBusConnection bus = QDBusConnection::systemBus();

    if (!bus.isConnected())
    {
        qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): cannot open a connection to D-Bus system.";

        return false;
    }

    QDBusInterface colordInterface
    (
        QLatin1String("org.freedesktop.ColorManager"),
        QLatin1String("/org/freedesktop/ColorManager"),
        QLatin1String("org.freedesktop.ColorManager"),
        bus
    );

    if (!colordInterface.isValid())
    {
        qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): colord service unavailable:"
                                  << bus.lastError().message();

        return false;
    }

    QDBusReply<QList<QDBusObjectPath>> devicesReply = colordInterface.call(
        QLatin1String("GetDevicesByKind"),
        QLatin1String("display")
    );

    if (!devicesReply.isValid())
    {
        qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): error querying display devices:"
                                    << devicesReply.error().message();

        return false;
    }

    const QList<QDBusObjectPath> displayDevices = devicesReply.value();

    if (displayDevices.isEmpty())
    {
        qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): no display devices registered.";

        return false;
    }

    QDBusObjectPath matchedDevice;
    int bestScore = 0;

    for (const QDBusObjectPath& candidatePath : displayDevices)
    {
        QDBusInterface deviceInterface
        (
            QLatin1String("org.freedesktop.ColorManager"),
            candidatePath.path(),
            QLatin1String("org.freedesktop.ColorManager.Device"),
            bus
        );

        if (!deviceInterface.isValid())
        {
            continue;
        }

        const QVariant kindVariant = deviceInterface.property("Kind");

        if (!kindVariant.isValid() || (kindVariant.toString() != QLatin1String("display")))
        {
            continue;
        }

        const QVariant enabledVariant = deviceInterface.property("Enabled");

        if (enabledVariant.isValid() && !enabledVariant.toBool())
        {
            continue;
        }

        const int score = scoreColordDeviceMatch(screen, deviceInterface);

        if (score > bestScore)
        {
            bestScore     = score;
            matchedDevice = candidatePath;
        }
    }

    // Single-display fallback when QScreen metadata is unavailable or unmatched.

    if (matchedDevice.path().isEmpty() && (displayDevices.size() == 1) && (screenNumber == 0))
    {
        matchedDevice = displayDevices.first();
    }

    if (matchedDevice.path().isEmpty())
    {
        qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): no matching display device for screen"
                                  << screenNumber << (screen ? screen->name() : QString());

        return false;
    }

    QDBusInterface deviceInterface
    (
        QLatin1String("org.freedesktop.ColorManager"),
        matchedDevice.path(),
        QLatin1String("org.freedesktop.ColorManager.Device"),
        bus
    );

    if (!deviceInterface.isValid())
    {
        return false;
    }

    const QList<QDBusObjectPath> profilePaths = extractObjectPathList(deviceInterface.property("Profiles"));

    if (profilePaths.isEmpty())
    {
        qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): no profiles assigned to"
                                  << matchedDevice.path();

        return false;
    }

    const QDBusObjectPath defaultProfilePath = profilePaths.first();

    QDBusInterface profileInterface
    (
        QLatin1String("org.freedesktop.ColorManager"),
        defaultProfilePath.path(),
        QLatin1String("org.freedesktop.ColorManager.Profile"),
        bus
    );

    if (!profileInterface.isValid())
    {
        qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): invalid profile interface for"
                                    << defaultProfilePath.path();

        return false;
    }

    const QString filename = profileInterface.property("Filename").toString();

    if (filename.isEmpty())
    {
        qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): profile has no Filename property:"
                                  << defaultProfilePath.path();

        return false;
    }

    QFile profileFile(filename);

    if (!profileFile.open(QIODevice::ReadOnly))
    {
        qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): cannot open profile file" << filename;

        return false;
    }

    const QByteArray iccData = profileFile.readAll();
    profileFile.close();

    if (iccData.isEmpty())
    {
        return false;
    }

    IccProfile candidate(iccData);

    if (!candidate.open())
    {
        qCWarning(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): invalid ICC data in" << filename;

        return false;
    }

    profile = candidate;

    qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland (colord): found monitor profile for screen"
                              << screenNumber << ":" << profile.description();

    return true;
}

#endif // HAVE_DBUS

} // namespace

bool IccSettings::Private::hasWaylandColorManagerProtocol() const
{
#if defined(HAVE_WAYLAND) && defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN) && QT_CONFIG(wayland)

    if (!qGuiApp || QCoreApplication::closingDown())
    {
        return false;
    }

    auto* const waylandApp = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();

    if (!waylandApp)
    {
        return false;
    }

    struct wl_display* const display = waylandApp->display();

    if (!display)
    {
        return false;
    }

    QMutexLocker protocolLock(&s_waylandProtocolMutex);

    if (wl_display_get_error(display) != 0)
    {
        return false;
    }

    WaylandRegistryProbeState state;
    state.queue = wl_display_create_queue(display);

    if (!state.queue)
    {
        return false;
    }

    state.wrappedDisplay = static_cast<struct wl_display*>(wl_proxy_create_wrapper(display));

    if (!state.wrappedDisplay)
    {
        return false;
    }

    wl_proxy_set_queue(reinterpret_cast<struct wl_proxy*>(state.wrappedDisplay), state.queue);
    state.registry = wl_display_get_registry(state.wrappedDisplay);

    if (!state.registry)
    {
        return false;
    }

    wl_registry_add_listener(state.registry, &s_registryListener, &state);

    QElapsedTimer deadline;
    deadline.start();

    bool syncDone = false;
    ScopedSyncCallback syncCallback(wl_display_sync(state.wrappedDisplay));

    if (!syncCallback.callback)
    {
        return false;
    }

    wl_callback_add_listener(syncCallback.callback, &s_syncListener, &syncDone);

    if (!dispatchQueueUntil(display, state.queue, deadline, s_waylandTimeoutMs,
                            [&syncDone]() { return syncDone; }))
    {
        return false;
    }

    if (state.hasColorManager)
    {
        qCDebug(DIGIKAM_DIMG_LOG) << "ICM Wayland: wp_color_manager_v1 advertised; "
                                     "display color management handled by compositor";
    }

    return state.hasColorManager;

#else

    return false;

#endif
}

bool IccSettings::Private::profileFromWayland(QScreen* const screen,
                                              int screenNumber,
                                              IccProfile& profile)
{
    if (isCompositorColorManaged())
    {
        Q_UNUSED(screen);
        Q_UNUSED(screenNumber);
        Q_UNUSED(profile);

        return false;
    }

#ifdef HAVE_DBUS

    if (profileFromWaylandColord(screen, screenNumber, profile))
    {
        return true;
    }

#else

    Q_UNUSED(screen);
    Q_UNUSED(screenNumber);
    Q_UNUSED(profile);

#endif // HAVE_DBUS

    return false;
}

} // namespace Digikam
