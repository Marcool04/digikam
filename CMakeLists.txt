#
# SPDX-FileCopyrightText: 2010-2026, Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

set(CMAKE_MIN_VERSION   "3.16")

cmake_minimum_required(VERSION ${CMAKE_MIN_VERSION})

message(STATUS "CMake version       : ${CMAKE_VERSION}")

# -- Check host computer info used to compile ----------------------------------

if(APPLE)

    # NOTE: cmake 3.31 return an empty string with cmake_host_system_information()

    execute_process(
      COMMAND sw_vers -productName
      OUTPUT_VARIABLE MACOS_PRODUCT_NAME
      OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    execute_process(
      COMMAND sw_vers -productVersion
      OUTPUT_VARIABLE MACOS_PRODUCT_VERSION
      OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    set(CMAKE_HOST_PRETTY_NAME "${MACOS_PRODUCT_NAME} ${MACOS_PRODUCT_VERSION}")

else()

    cmake_host_system_information(RESULT CMAKE_HOST_PRETTY_NAME QUERY DISTRIB_PRETTY_NAME)

endif()

message(STATUS "Host used to compile: ${CMAKE_HOST_PRETTY_NAME}")

# ==============================================================================
# Information to update before to release this package.

# digiKam version
set(DIGIKAM_MAJOR_VERSION "9")
set(DIGIKAM_MINOR_VERSION "3")
set(DIGIKAM_PATCH_VERSION "0")

# Suffix to add at end of version string. Usual values are:
# "-git"   : alpha code unstable from git. Do not use in production
# "-beta1" : beta1 release.
# "-beta2" : beta2 release.
# "-beta3" : beta3 release.
# "-rc"    : release candidate.
# ""       : final release. Can be used in production.
set(DIGIKAM_SUFFIX_VERSION "")

# ==============================================================================
# Set env. variables accordingly.

# NOTE: This string is used to set libdigikamcore and libdigikamdatabase SO version ID
set(DIGIKAM_VERSION_SHORT
    "${DIGIKAM_MAJOR_VERSION}.${DIGIKAM_MINOR_VERSION}.${DIGIKAM_PATCH_VERSION}"
)

set(DIGIKAM_VERSION_STRING
    "${DIGIKAM_VERSION_SHORT}${DIGIKAM_SUFFIX_VERSION}"
)

# Core Database XML version
# We must set this variable here at top level because it is used in both
# libs/database/core and data/database
# Version history:
# 1 : Original database XML file, published in production.
# 2 : 08-08-2014 : Fix Images.names field size (see bug #327646).
# 3 : 05/11/2015 : Add Face DB schema.
set(DBCORECONFIG_XML_VERSION "3")

# ==============================================================================

project(digikam
        VERSION ${DIGIKAM_VERSION_SHORT}
        LANGUAGES CXX C)

message(STATUS "----------------------------------------------------------------------------------")
message(STATUS "Starting CMake configuration for ${PROJECT_NAME}")
message(STATUS "")
message(STATUS "Target Build Type: ${CMAKE_BUILD_TYPE}")

# Extra check to detect Qt core with minimal version before to continue.

set(QT6_MIN_VERSION     "6.8.0")
set(CMAKE_MODULE_PATH
                      ${CMAKE_SOURCE_DIR}/core/cmake/modules
                      ${CMAKE_SOURCE_DIR}/core/cmake/macros
                      ${CMAKE_SOURCE_DIR}/core/cmake/rules
)

# Must be done before ECM checks.

include(RulesFindQtCore)

set(ECM_MIN_VERSION             "6.19.0")
set(CMAKE_CXX_STANDARD          20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

### ECM setup #########################################################################################################

find_package(ECM ${ECM_MIN_VERSION} CONFIG REQUIRED)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH}
                      ${ECM_MODULE_PATH}
)

# KDE Framework macros
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
remove_definitions(-DQT_NO_FOREACH)

# ECM macros
include(ECMSetupVersion)
include(ECMOptionalAddSubdirectory)
include(ECMMarkNonGuiExecutable)
include(ECMGenerateHeaders)
include(ECMGeneratePriFile)
include(ECMInstallIcons)
include(ECMAddAppIcon)
include(ECMPoQmTools)
include(ECMAddTests)
include(ECMMarkAsTest)

# Cmake macros
include(CMakePackageConfigHelpers)
include(GenerateExportHeader)
include(CheckFunctionExists)
include(FeatureSummary)

# Local macros
include(MacroUtils)
include(MacroCompiler)
include(MacroCcache)
include(MacroOpenCV)
include(MacroJPEG)
include(MacroBoolTo01)

#######################################################################################################################

APPLY_COMMON_POLICIES()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /permissive-")
    add_compile_options(/bigobj)
endif()

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(GLOBAL PROPERTY AUTOGEN_TARGETS_FOLDER "Generated")

message(STATUS "Compiler is         : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")

#######################################################################################################################

include(RulesOptionDefinitions)

#######################################################################################################################

if(ENABLE_GUI_TRANSLATIONS AND NOT MSVC)
    set_property(GLOBAL PROPERTY ALLOW_DUPLICATE_CUSTOM_TARGETS 1)
endif()

if(BUILD_TESTING)
    include(CTest)
endif()

######################################################################################################################

message(STATUS "----------------------------------------------------------------------------------")
message(STATUS "Top level compilation configuration for ${PROJECT_NAME}")
message(STATUS "")

if(ENABLE_DIGIKAM_CORE)
    message(STATUS "${PROJECT_NAME} will be compiled....................... YES")
else()
    message(STATUS "${PROJECT_NAME} will be compiled....................... NO")
endif()

if(ENABLE_GUI_TRANSLATIONS)
    message(STATUS "Translations will be compiled.................. YES")
else()
    message(STATUS "Translations will be compiled.................. NO")
endif()

if(BUILD_TESTING)
    message(STATUS "Tests code will be compiled.................... YES")
else()
    message(STATUS "Tests code will be compiled.................... NO")
endif()

######################################################################################################################
# API documentation generation

include(RulesDoxygen)

######################################################################################################################

if(ENABLE_DIGIKAM_CORE)
    add_subdirectory(core)
endif()

if(ENABLE_GUI_TRANSLATIONS)
    find_package(Gettext REQUIRED)
    find_package(KF6I18n NO_MODULE)
    ki18n_install(po)
endif()

if(BUILD_TESTING)

    # Some unit tests require data from the external "Digikam Test Data" git repository.
    # https://invent.kde.org/graphics/digikam-test-data
    #
    # The data is cloned automatically at build time when it is missing at configure time
    # and a git-lfs binary is available.
    # The clone target cannot be generated when the data already exists: git clone fails on
    # an existing destination, and every new build directory re-runs OUTPUT rules, so any
    # additional configured build directory in a source tree with the data present would
    # otherwise fail to build.
    #
    if(NOT EXISTS ${CMAKE_SOURCE_DIR}/test-data)

        # Avoid git's multi-second autocorrection wait when git-lfs is missing.
        execute_process(COMMAND git -c help.autocorrect=0 lfs version
                        RESULT_VARIABLE GIT_LFS_VERSION_RESULT
                        OUTPUT_QUIET
                        ERROR_QUIET)

        if(GIT_LFS_VERSION_RESULT EQUAL 0)

            # The clone carries the LFS filter on its own command line: -c outranks every
            # config file, so the clone works no matter where 'git lfs install' wrote the
            # filter, and a stale filter command is overridden.
            add_custom_command(OUTPUT  ${CMAKE_SOURCE_DIR}/test-data
                               COMMENT "Checkout unit-test data repository. Please wait..."
                               VERBATIM
                               COMMAND git
                               ARGS    "-c" "filter.lfs.process=git-lfs filter-process"
                                       "-c" "filter.lfs.clean=git-lfs clean -- %f"
                                       "-c" "filter.lfs.smudge=git-lfs smudge -- %f"
                                       "-c" "filter.lfs.required=true"
                                       clone https://invent.kde.org/graphics/digikam-test-data.git ${CMAKE_SOURCE_DIR}/test-data
            )
            add_custom_target(test-data ALL DEPENDS ${CMAKE_SOURCE_DIR}/test-data)

        else()

            message(WARNING "git-lfs is required to clone the digiKam test data, but no git-lfs binary was found. "
                            "The test data will not be cloned; tests that need it will fail or be skipped. "
                            "Install git-lfs and re-run CMake.")

        endif()

    endif()

endif()
