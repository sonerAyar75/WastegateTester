# SPDX-License-Identifier: GPL-3.0-or-later
# wt_core - platform-independent C++17 core (no Qt / .NET dependency)
#
# Contents:
#   - protocol/      : protocol SHARED with the firmware (C99)
#   - firmware-app/  : application layer SHARED with the firmware (C++98) -> run by the simulator
#   - core/          : PC side (Device, TestSession, SimulatedDevice ...)

add_library(wt_core STATIC
    ../protocol/wt_protocol.c
    ../protocol/wt_protocol.h

    ../firmware-app/wt_fw_config.h
    ../firmware-app/Hal.h
    ../firmware-app/PositionController.h
    ../firmware-app/PositionController.cpp
    ../firmware-app/App.h
    ../firmware-app/App.cpp

    include/wt/Types.h
    include/wt/ITransport.h
    include/wt/Device.h
    include/wt/TestSession.h
    include/wt/SimulatedDevice.h
    include/wt/SimulatorTransport.h

    src/Types.cpp
    src/Device.cpp
    src/TestSession.cpp
    src/SimulatedDevice.cpp
)

target_include_directories(wt_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../protocol
    ${CMAKE_CURRENT_SOURCE_DIR}/../firmware-app
)

target_compile_features(wt_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(wt_core PRIVATE /W4)
else()
    target_compile_options(wt_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
