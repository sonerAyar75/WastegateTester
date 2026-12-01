# Qt Serial Port istege bagli: kurulu degilse arayuz sadece simulatorle derlenir.
# (Qt Maintenance Tool -> Qt 6.x -> Additional Libraries -> Qt Serial Port)
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
# Ayri ve REQUIRED'siz arama: Qt Creator'in paket yardimcisi (maintenance_tool_provider)
# OPTIONAL_COMPONENTS'i de zorunlu sayip yapilandirmayi durduruyor.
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
    message(WARNING "WastegateTester: Qt Serial Port BULUNAMADI - arayuz sadece simulatorle calisacak. "
                    "Gercek cihaz icin Qt Maintenance Tool'dan 'Qt Serial Port' modulunu kurun.")
endif()

set_target_properties(WastegateTesterGui PROPERTIES
    WIN32_EXECUTABLE ON
    OUTPUT_NAME "WastegateTester"
)
