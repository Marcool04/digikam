#
# SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

APPLY_COMMON_POLICIES()

# -- test the MarbleDirs plugin path lookups -----------------------------------------------------

ecm_add_tests(${CMAKE_CURRENT_SOURCE_DIR}/marbledirs_utest.cpp

              NAME_PREFIX

              "digikam-"

              LINK_LIBRARIES

              digikamcore

              ${COMMON_TEST_LINK}
)

# -- test the Marble plugin loading from the build tree ------------------------------------------

ecm_add_tests(${CMAKE_CURRENT_SOURCE_DIR}/pluginmanager_utest.cpp

              NAME_PREFIX

              "digikam-"

              LINK_LIBRARIES

              digikamcore

              ${COMMON_TEST_LINK}
)
