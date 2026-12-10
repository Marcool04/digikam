#
# SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
# SPDX-FileCopyrightText: 2026 by Madhur Dhillon, <madhurdhillon7 at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

# NOTE: Wayland client API and color-management-v1 protocol are used to manage Monitor Profiles with LCMS

set(HAVE_WAYLAND                  FALSE)
set(HAVE_WAYLAND_COLOR_MANAGEMENT FALSE)
set(WAYLAND_COLOR_MANAGEMENT_XML  "")

if(UNIX AND NOT APPLE)

    find_package(Wayland COMPONENTS Client QUIET)
    find_package(WaylandScanner QUIET)
    find_package(WaylandProtocols QUIET)

    if(Wayland_Client_FOUND)

        set(HAVE_WAYLAND TRUE)

        if(WaylandScanner_FOUND AND WaylandProtocols_FOUND AND WaylandProtocols_DATADIR)

            set(_wayland_cm_xml "${WaylandProtocols_DATADIR}/staging/color-management/color-management-v1.xml")

            if(EXISTS "${_wayland_cm_xml}" AND ("${QT_VERSION}" VERSION_GREATER_EQUAL "6.7.0"))

                set(WAYLAND_COLOR_MANAGEMENT_XML  "${_wayland_cm_xml}")
                set(HAVE_WAYLAND_COLOR_MANAGEMENT TRUE)

            endif()

        endif()

    endif()

endif()

MACRO_BOOL_TO_01(HAVE_WAYLAND                  HAVE_LIBWAYLAND)
MACRO_BOOL_TO_01(HAVE_WAYLAND_COLOR_MANAGEMENT HAVE_WAYLAND_CM)
