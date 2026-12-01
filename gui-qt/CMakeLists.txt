# SPDX-License-Identifier: GPL-3.0-or-later
# Qt Serial Port is optional: without it the GUI is built with the simulator only.
# (Qt Maintenance Tool -> Qt 6.x -> Additional Libraries -> Qt Serial Port)
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
# Separate search without REQUIRED: Qt Creator's package helper (maintenance_tool_provider)
# treats OPTIONAL_COMPONENTS as required and would stop the configuration.
find_package(Qt6SerialPort QUIET)

qt_standard_project_setup()

qt_add_executable(WastegateTesterGui
    main.cpp
    MainWindow.h
    MainWindow.cpp
    PlotWidget.h
    PlotWidget.cpp
)

target_link_libraries(WastegateTesterGui PRIVATE
    wt_core
    Qt6::Widgets
)

if(TARGET Qt6::SerialPort)
    target_sources(WastegateTesterGui PRIVATE SerialTransport.h SerialTransport.cpp)
    target_link_libraries(WastegateTesterGui PRIVATE Qt6::SerialPort)
    target_compile_definitions(WastegateTesterGui PRIVATE WT_HAS_SERIALPORT=1)
    message(STATUS "WastegateTester: Qt Serial Port bulundu - seri port destegi acik")
else()
    message(WARNING "WastegateTester: Qt Serial Port NOT FOUND - the GUI will work with the simulator only. "
                    "For a real device install the 'Qt Serial Port' module with the Qt Maintenance Tool.")
endif()

set_target_properties(WastegateTesterGui PROPERTIES
    WIN32_EXECUTABLE ON
    OUTPUT_NAME "WastegateTester"
)
