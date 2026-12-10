#
# SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

APPLY_COMMON_POLICIES()

include_directories(
    $<TARGET_PROPERTY:Qt6::Test,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:Qt6::Gui,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:Qt6::Sql,INTERFACE_INCLUDE_DIRECTORIES>

    $<TARGET_PROPERTY:KF6::ConfigCore,INTERFACE_INCLUDE_DIRECTORIES>

    ${CMAKE_SOURCE_DIR}/core/utilities/import/backend
)

# DKCamera carries no export macro, so the backend unit is compiled in here
# rather than linked; digikamgui still provides what its constructor needs.

ecm_add_test(${CMAKE_CURRENT_SOURCE_DIR}/dkcameraport_utest.cpp
             ${CMAKE_SOURCE_DIR}/core/utilities/import/backend/dkcamera.cpp

             TEST_NAME

             dkcameraport_utest

             NAME_PREFIX

             "digikam-"

             LINK_LIBRARIES

             digikamcore
             digikamdatabase
             digikamgui

             ${COMMON_TEST_LINK}
)
