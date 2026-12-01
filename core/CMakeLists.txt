# wt_core - platformdan bagimsiz C++17 core (Qt / .NET bagimliligi yok)
#
# Icerir:
#   - protocol/      : firmware ile ORTAK protokol (C99)
#   - firmware-app/  : firmware ile ORTAK uygulama katmani (C++98) -> simulator bunu calistirir
#   - core/          : PC tarafi (Device, TestSession, SimulatedDevice ...)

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
