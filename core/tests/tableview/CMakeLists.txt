#
# SPDX-FileCopyrightText: 2026 by Andreas Winther <git.tumble747@simplelogin.com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

APPLY_COMMON_POLICIES()

include_directories(
    $<TARGET_PROPERTY:Qt6::Core,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:Qt6::Gui,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:Qt6::Test,INTERFACE_INCLUDE_DIRECTORIES>

    ${CMAKE_SOURCE_DIR}/core/app/views/tableview
    ${CMAKE_SOURCE_DIR}/core/app/items/utils
    ${CMAKE_SOURCE_DIR}/core/app/utils
)

# The tableview classes carry no export macro, so they are hidden in
# libdigikamgui.so and the units under test are compiled in here directly,
# like itemmove_utest does with itemalbummodel.cpp.

set(tableview_SRCS
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_selection_model_syncer.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_model.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_columnfactory.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_audiovideo.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_digikam.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_file.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_geo.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_item.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_photo.cpp
    ${CMAKE_SOURCE_DIR}/core/app/views/tableview/tableview_column_thumbnail.cpp
)

ecm_add_tests(${CMAKE_CURRENT_SOURCE_DIR}/tableview_selectionsyncer_utest.cpp

              NAME_PREFIX

              "digikam-"

              LINK_LIBRARIES

              digikamcore
              digikamdatabase
              digikamgui

              ${COMMON_TEST_LINK}
)

target_sources(tableview_selectionsyncer_utest PRIVATE ${tableview_SRCS})
