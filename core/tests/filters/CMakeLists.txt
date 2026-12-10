#
# SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

APPLY_COMMON_POLICIES()

include_directories(
    $<TARGET_PROPERTY:Qt6::Core,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:Qt6::Gui,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:Qt6::Test,INTERFACE_INCLUDE_DIRECTORIES>

    $<TARGET_PROPERTY:KF6::XmlGui,INTERFACE_INCLUDE_DIRECTORIES>
)

#------------------------------------------------------------------------

set(autocrop_cli_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/autocrop_cli.cpp)
add_executable(autocrop_cli ${autocrop_cli_SRCS})
ecm_mark_nongui_executable(autocrop_cli)

target_link_libraries(autocrop_cli

                      digikamcore

                      ${COMMON_TEST_LINK}
)

#------------------------------------------------------------------------

if(LensFun_FOUND)

    include_directories(${LENSFUN_INCLUDE_DIRS})

    set(lensfuniface_cli_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/lensfuniface_cli.cpp)
    add_executable(lensfuniface_cli ${lensfuniface_cli_SRCS})
    ecm_mark_nongui_executable(lensfuniface_cli)

    target_link_libraries(lensfuniface_cli

                          digikamcore

                          ${COMMON_TEST_LINK}
    )

endif()

#------------------------------------------------------------------------

set(nrestimate_cli_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/nrestimate_cli.cpp)
add_executable(nrestimate_cli ${nrestimate_cli_SRCS})
ecm_mark_nongui_executable(nrestimate_cli)

target_link_libraries(nrestimate_cli

                      digikamcore
                      digikamdatabase

                      ${COMMON_TEST_LINK}
)

#------------------------------------------------------------------------

ecm_add_tests(${CMAKE_CURRENT_SOURCE_DIR}/tagfilterview_utest.cpp

              NAME_PREFIX

              "digikam-"

              LINK_LIBRARIES

              digikamcore
              digikamdatabase
              digikamgui

              ${COMMON_TEST_LINK}
)

target_include_directories(tagfilterview_utest PRIVATE ${CMAKE_SOURCE_DIR}/core/app/filters)
