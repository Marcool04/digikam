# An useful macro to manage sanitizer rules
#
# SPDX-FileCopyrightText: 2010-2026 by Gilles Caulier, <caulier dot gilles at gmail dot com>
#
# SPDX-License-Identifier: BSD-3-Clause
#

macro(ENABLE_COMPILER_SANITIZERS)

    # Only one shadow-memory sanitizer can be linked into the same binary: address, memory, and
    # thread reserve the process shadow memory with incompatible encodings, and the compilers
    # reject the combinations. UndefinedBehaviorSanitizer does not use shadow memory and composes
    # with any of them, hence the separate ENABLE_UBSAN switch.

    if(ENABLE_SANITIZERS)

        message(WARNING "ENABLE_SANITIZERS is deprecated. Use ENABLE_SANITIZER=<address|memory|thread> instead.")

        if(NOT ENABLE_SANITIZER OR ENABLE_SANITIZER STREQUAL "off")
            set(ENABLE_SANITIZER "address")
        endif()

    endif()

    if(ENABLE_SANITIZER AND NOT (ENABLE_SANITIZER STREQUAL "off"))

        if(NOT ENABLE_SANITIZER MATCHES "^(address|memory|thread)$")
            message(FATAL_ERROR "Invalid ENABLE_SANITIZER value '${ENABLE_SANITIZER}'. Use one of: off, address, memory, thread.")
        endif()

        if(ENABLE_SANITIZER STREQUAL "address")

            include(FindASan)

            if(NOT HAVE_ADDRESS_SANITIZER)
                message(FATAL_ERROR "AddressSanitizer is not usable with this compiler. With GCC, install the libasan package.")
            endif()

            message(STATUS "Found AddressSanitizer: ${CMAKE_CXX_FLAGS_ASAN}")

        elseif(ENABLE_SANITIZER STREQUAL "thread")

            include(FindTSan)

            if(NOT HAVE_THREAD_SANITIZER)
                message(FATAL_ERROR "ThreadSanitizer is not usable with this compiler. With GCC, install the libtsan package.")
            endif()

            message(STATUS "Found ThreadSanitizer: ${CMAKE_CXX_FLAGS_TSAN}")

        else()

            include(FindMSan)

            if(NOT HAVE_MEMORY_SANITIZER)
                message(FATAL_ERROR "MemorySanitizer requires Clang and its MSan runtime; this compiler is ${CMAKE_CXX_COMPILER_ID}.")
            endif()

            message(STATUS "Found MemorySanitizer: ${CMAKE_CXX_FLAGS_MSAN}")

        endif()

        list(APPEND ECM_ENABLE_SANITIZERS ${ENABLE_SANITIZER})

    endif()

    if(ENABLE_UBSAN)

        include(FindUBSan)

        if(NOT HAVE_UNDEFINED_BEHAVIOR_SANITIZER)
            message(FATAL_ERROR "UndefinedBehaviorSanitizer is not usable with this compiler. With GCC, install the libubsan package.")
        endif()

        message(STATUS "Found UndefinedBehaviorSanitizer: ${CMAKE_CXX_FLAGS_UBSAN}")

        list(APPEND ECM_ENABLE_SANITIZERS "undefined")

    endif()

    if(ECM_ENABLE_SANITIZERS)

        message(STATUS "Building with sanitizers: ${ECM_ENABLE_SANITIZERS}")
        include(ECMEnableSanitizers)

        if("undefined" IN_LIST ECM_ENABLE_SANITIZERS)

            # The vptr check references the typeinfo of every polymorphic type used in
            # virtual calls, adding link-time dependencies on libraries the target does
            # not link (e.g. QApplication from Qt6Widgets, with --no-undefined).

            string(APPEND CMAKE_CXX_FLAGS " -fno-sanitize=vptr")

        endif()

    endif()

endmacro()
