# SPDX-License-Identifier: GPL-3.0-or-later
# WastegateTester - PC side: core library, tests, Qt GUI and API documentation.
# The AVR firmware is built with Atmel Studio (firmware/WastegateFirmware.atsln).
cmake_minimum_required(VERSION 3.16)

project(WastegateTester VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)

option(WT_BUILD_GUI   "Qt arayuzunu derle"  ON)
option(WT_BUILD_TESTS "Core testlerini derle" ON)
option(WT_BUILD_DOCS  "Add the 'docs' target (Doxygen API documentation)" ON)

if(MSVC)
    # Source files are UTF-8 (Turkish UI strings)
    add_compile_options(/utf-8)
endif()

add_subdirectory(core)

if(WT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(WT_BUILD_GUI)
    add_subdirectory(gui-qt)
endif()

# API documentation: cmake --build <build dir> --target docs
# Uses the Doxyfile in the repository root; output goes to docs/api/html.
if(WT_BUILD_DOCS)
    find_package(Doxygen QUIET)
    if(DOXYGEN_FOUND)
        add_custom_target(docs
            COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "Generating API documentation with Doxygen (docs/api/html)"
            VERBATIM)
    else()
        message(STATUS "WastegateTester: Doxygen not found - 'docs' target disabled")
    endif()
endif()
