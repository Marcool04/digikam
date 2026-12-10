#
# SPDX-FileCopyrightText: 2026 by Christian McHugh <mchugh19@users.noreply.github.com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

APPLY_COMMON_POLICIES()

include(MacroDPlugins)

# KWallet is optional: it only stores the API key, and the
# Windows, macOS and AppImage bundle builds do not ship it
# (bug 529560). Without the target the plugin builds with the
# config-file fallback for the key instead.
set(immichplugin_DEPENDS KF6::KIOWidgets)

set(immichplugin_INCLUDE_DIRS
                    $<TARGET_PROPERTY:Qt6::Widgets,INTERFACE_INCLUDE_DIRECTORIES>
                    $<TARGET_PROPERTY:Qt6::Core,INTERFACE_INCLUDE_DIRECTORIES>
                    $<TARGET_PROPERTY:Qt6::Network,INTERFACE_INCLUDE_DIRECTORIES>

                    $<TARGET_PROPERTY:KF6::ConfigCore,INTERFACE_INCLUDE_DIRECTORIES>
                    $<TARGET_PROPERTY:KF6::I18n,INTERFACE_INCLUDE_DIRECTORIES>
                    $<TARGET_PROPERTY:KF6::KIOWidgets,INTERFACE_INCLUDE_DIRECTORIES>
)

if(TARGET KF6::Wallet)
    list(APPEND immichplugin_INCLUDE_DIRS
                    $<TARGET_PROPERTY:KF6::Wallet,INTERFACE_INCLUDE_DIRECTORIES>)
    list(APPEND immichplugin_DEPENDS KF6::Wallet)
    add_compile_definitions(HAVE_KF6WALLET)
endif()

include_directories(${immichplugin_INCLUDE_DIRS})

set(immichplugin_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/immichplugin.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichsession.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichtalker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_albums.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_thumbs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_upload.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_identity.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_restore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_sync.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/immichwindow_download.cpp
)

# The icons are embedded in the binary as well as installed
# with the theme, so the plugin shows them however it was built.
qt_add_resources(immichplugin_RCC_SRCS
                 ${CMAKE_CURRENT_SOURCE_DIR}/immich_icons.qrc
)

DIGIKAM_ADD_GENERIC_PLUGIN(NAME    Immich
                           SOURCES ${immichplugin_SRCS} ${immichplugin_RCC_SRCS}
                           DEPENDS ${immichplugin_DEPENDS}
)

add_subdirectory(icons)
