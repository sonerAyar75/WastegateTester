# WastegateTester {#mainpage}

Test bench for turbocharger **wastegate actuators and position sensors**:
AVR firmware, a shared serial protocol, a platform-independent C++ core and
a Qt desktop application in a single repository.

The device drives the actuator with a DC motor through an L298N H-bridge,
measures its position with an analog sensor and runs manual, automatic and
sensor tests. It can be operated from its own LCD menu or from the PC; both
sides see and control the same test.

## Single source of truth

The code that defines the behaviour lives in **one place** and is compiled
everywhere it is needed:

| Code | Compiled into |
|---|---|
| `protocol/`: framing, CRC, messages (C99), see @ref protocol | AVR firmware, PC core, simulator |
| `firmware-app/`: test flow, commands, PID (C++98), see @ref firmware_app | AVR firmware, PC simulator |

The simulator is therefore not an imitation of the firmware, it @b is the
firmware application running on a software model of the motor and the sensor
(wt::SimulatedDevice). Any behaviour change made in the firmware is seen
immediately by the simulator, the tests and the GUI.

## Layers

@verbatim
                 +--------------------------- PC / Qt device ---------------------------+
   User -------> |  gui-qt (Qt): MainWindow, PlotWidget                                 |
                 |    |                                                                 |
                 |    v                                                                 |
                 |  core: wt::Device ---- wt::TestSession                               |
                 |    |                                                                 |
                 |    v                                                                 |
                 |  wt::ITransport --+-- SerialTransport (QSerialPort) ----------+      |
                 |                   +-- wt::SimulatorTransport                  |      |
                 |                          +-- wt::SimulatedDevice              |      |
                 |                                +-- wtfw::App   <- SAME CODE   |      |
                 |                                +-- motor model (Hal)          |      |
                 +---------------------------------------------------------------+------+
                                                                          UART 115200 8N1
                 +------------------------- AVR (Mega 2560) ---------------------+------+
                 |  wtfw::App   <- SAME CODE   <-------------------------------- +      |
                 |    | wtfw::Hal                                                       |
                 |    v                                                                 |
                 |  AvrHal -- MotorDriver (PWM, ADC, encoder) -- SysTick -- Uart0       |
   Buttons ----> |  Menu: Manager -- Lcd (TestPage shows the App state)                 |
                 +----------------------------------------------------------------------+
@endverbatim

| Module | Language | Contents |
|---|---|---|
| @ref protocol | C99 | wt_protocol.h: frame format, CRC-16/CCITT-FALSE, streaming parser, payload encoders |
| @ref firmware_app | C++98 | wtfw::App, wtfw::PositionController, wtfw::Hal, wt_fw_config.h |
| @ref firmware_hal | C++98, AVR | AvrHal, MotorDriver, Uart0, SysTick, Lcd, Board.h (no Arduino library) |
| @ref firmware_menu | C++98, AVR | Manager (main loop), Page / TestPage (LCD screens) |
| @ref core | C++17 | wt::Device, wt::TestSession, wt::SimulatedDevice, wt::ITransport |
| @ref gui | C++17, Qt 6 | MainWindow, PlotWidget, SerialTransport |
| @ref tests | C++17 | test_main.cpp: protocol, application and core tests |

## Test flow

@verbatim
   IDLE --START_TEST--> RUNNING --STOP_TEST--+--(manual / sensor)--> PARKING --> IDLE
                                             +--(automatic)----------------------> IDLE (brake)
@endverbatim

- **Manual:** the target comes from the PC (#WT_CMD_SET_TARGET) or the encoder.
- **Automatic:** the device sweeps the target between #WT_FW_TARGET_MIN and #WT_FW_TARGET_MAX.
- **Sensor:** like manual; the sensor voltage is shown and recorded.

While a test runs the device sends #WT_MSG_TELEMETRY every 50 ms. The PC
records it in a wt::TestSession, evaluates PASS/FAIL (automatic test only)
and exports CSV.

## Where to change things

| Task | Where |
|---|---|
| Change timing, limits or default PID gains | firmware-app/wt_fw_config.h |
| Try a different control algorithm | wtfw::PositionController (firmware-app/PositionController.cpp) |
| Add a serial command | See the checklist in wtfw::App |
| Port to another board or motor driver | Write a new wtfw::Hal implementation (like AvrHal) |
| Change pins | firmware/WastegateFirmware/Hardware/Board.h |
| Change pass/fail limits | wt::TestCriteria |

## Building

### PC (core, tests, GUI)

Requirements: CMake 3.16+, a C++17 compiler, Qt 6.2+ (Widgets; Serial Port
optional, without it only the simulator is available).

@code{.sh}
cmake -S . -B build -DCMAKE_PREFIX_PATH=<path to Qt>
cmake --build build
ctest --test-dir build
@endcode

Options: `-DWT_BUILD_GUI=OFF` builds only the core and the tests,
`-DWT_BUILD_TESTS=OFF` skips the tests.

### Firmware

Open `firmware/WastegateFirmware.atsln` in Atmel Studio 7 (avr-gcc) and build.
The files in `protocol/` and `firmware-app/` are linked into the project, not
copied, so keep the folder structure intact.

### This documentation

@code{.sh}
doxygen Doxyfile                    # from the repository root
# or
cmake --build build --target docs   # when Doxygen was found by CMake
@endcode

The HTML output is written to `docs/api/html/`. Install Graphviz to get the
class and include diagrams.

## Further reading

- Protocol reference (Turkish): docs/PROTOKOL.md
- Architecture and extension guide (Turkish): docs/MIMARI.md
- Project README (Turkish): README.md

## License

Copyright (C) 2024-2026 Soner Ayar.

WastegateTester is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option) any
later version. See `LICENSE` and, for third-party components,
`THIRD_PARTY_NOTICES.md`.
