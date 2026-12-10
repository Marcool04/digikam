# Script to build libicu for digiKam bundle.
#
# SPDX-FileCopyrightText: 2015-2026 by Gilles Caulier  <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#
#

SET(EXTPREFIX_libicu "${EXTPREFIX}/local")

if(CMAKE_GENERATOR MATCHES "Makefiles")

    # Preserve recursive Make and jobserver handling for Makefile generators.
    set(ICU_MAKE_EXECUTABLE "$(MAKE)")

else()

    find_program(ICU_MAKE_EXECUTABLE NAMES gmake make)

    if(NOT ICU_MAKE_EXECUTABLE)
        # Defer the missing-tool failure until ICU is built, not unrelated targets.
        set(ICU_MAKE_EXECUTABLE make)
    endif()

endif()

ExternalProject_Add(ext_libicu
    DOWNLOAD_DIR ${EXTERNALS_DOWNLOAD_DIR}
    URL https://github.com/unicode-org/icu/archive/refs/tags/release-69-1.tar.gz
    URL_MD5 135125f633864285d637db5c01e0388b

    CONFIGURE_COMMAND cd <SOURCE_DIR>/icu4c/source &&
                      ./configure --prefix ${EXTPREFIX_libicu}
                                  --enable-tests=no
                                  --enable-samples=no
                                  --with-data-packaging=library
                                  --disable-renaming

    BUILD_COMMAND cd <SOURCE_DIR>/icu4c/source && ${ICU_MAKE_EXECUTABLE}

    INSTALL_COMMAND cd <SOURCE_DIR>/icu4c/source && ${ICU_MAKE_EXECUTABLE} install

    UPDATE_COMMAND ""
    BUILD_IN_SOURCE 1
    ALWAYS 0
)
