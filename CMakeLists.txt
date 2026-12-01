cmake_minimum_required(VERSION 3.16)

project(WastegateTester VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)

option(WT_BUILD_GUI   "Qt arayuzunu derle"  ON)
option(WT_BUILD_TESTS "Core testlerini derle" ON)

if(MSVC)
    # Kaynak dosyalar UTF-8 (Turkce karakterler)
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
