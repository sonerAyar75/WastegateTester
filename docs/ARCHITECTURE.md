# Architecture and Extension Guide

This document explains how the project is split into layers and **where to make a change or an addition**.

## Core principle: a single source

The code that defines the behaviour lives **in one place** and the same code is compiled everywhere:

| Code | Compiled into |
|---|---|
| `protocol/` — frame format, CRC, messages (C99) | AVR firmware, PC core, simulator |
| `firmware-app/` — test flow, commands, PID (C++98) | AVR firmware, PC simulator |

The simulator is therefore **not an imitation of the firmware, it is the firmware**. When a behaviour changes in the firmware, the simulator, the tests and the GUI automatically see the same behaviour.

## Layers

```
                 ┌─────────────────────────── PC / Qt device ──────────────────────────┐
                 │                                                                     │
   User ───────► │  gui-qt (Qt)                                                        │
                 │    │                                                                │
                 │    ▼                                                                │
                 │  core: wt::Device ── wt::TestSession                                │
                 │    │                                                                │
                 │    ▼                                                                │
                 │  ITransport ──┬── SerialTransport (QSerialPort) ─────────┐          │
                 │               └── SimulatorTransport                     │          │
                 │                      └── SimulatedDevice                 │          │
                 │                            ├── firmware-app/App  ◄─ SAME CODE       │
                 │                            └── SimHal + motor model     │          │
                 └──────────────────────────────────────────────────────────┼──────────┘
                                                                     UART 115200
                 ┌──────────────────────── AVR (Mega 2560) ─────────────────┼──────────┐
                 │  firmware-app/App  ◄─ SAME CODE ◄────────────────────────┘          │
                 │    │ Hal interface                                                  │
                 │    ▼                                                                │
                 │  AvrHal ── MotorDriver (PWM, ADC, encoder) ── SysTick ── Uart0      │
                 │                                                                     │
   Buttons ────► │  Menu/Manager ── LCD (TestPage shows the App state)                 │
                 └─────────────────────────────────────────────────────────────────────┘
```

| Layer | Responsibility | Depends on |
|---|---|---|
| `protocol/` | Frame format, CRC, message encoding | Nothing (C99) |
| `firmware-app/` | Command table, test flow, timing, PID | Only `protocol/` and the `Hal` interface |
| `firmware/…/Hardware` | AVR registers, pins, interrupts (no Arduino library) | Only avr-libc |
| `firmware/…/Menu` | LCD menu, buttons | `firmware-app`, `Hardware/Lcd` |
| `core/` | PC-side device model, recording / analysis, simulator | `protocol/`, `firmware-app/` (no Qt) |
| `gui-qt/` | Screen and user interaction | `core/`, Qt |

**Rule:** a layer only knows the layers below it. `firmware-app` does not know the AVR, `core` does not know Qt.

## How to

### Add a new command (e.g. "sensor calibration")

1. `protocol/wt_protocol.h` — add the `WT_CMD_CALIBRATE` code and, if needed, the payload struct and its encode/decode functions.
2. `firmware-app/App.h` — declare `void cmdCalibrate(const wt_frame_t& f);`.
3. `firmware-app/App.cpp` — add the row `{ WT_CMD_CALIBRATE, <length>, &App::cmdCalibrate }` to the `kCommands` table and implement the function.
4. `core/include/wt/Device.h` and `.cpp` — add a `uint8_t calibrate(...)` function that sends it. Handle a new reply message in `handleFrame`.
5. `tests/test_main.cpp` — write a test against the simulator. Because the simulator runs the same firmware code, this test also covers the behaviour on the board.
6. `docs/PROTOCOL.md` — add it to the tables.

Increase `WT_PROTOCOL_VERSION` if the change is not backward compatible.

### Add a new test mode (e.g. "step test")

1. `protocol/wt_protocol.h` — `WT_MODE_STEP`.
2. `firmware-app/App.cpp`:
   - extend the range check in `startTest`,
   - generate the target in `poll()` (similar to the automatic sweep block),
   - decide in `stopTest` how it stops (park / brake).
3. `core/include/wt/Types.h` — `TestMode::Step` and `toString`.
4. `gui-qt/MainWindow.cpp` — a button.
5. `firmware/…/Menu` — if it should be on the LCD too, a menu row in `Item.cpp` and a `case` in `Manager::right()`.

### Change the control algorithm

`firmware-app/PositionController.*` does this job on its own. The inputs are the position and the target, the outputs are the drive direction and the PWM. Changing this class is enough for a new algorithm; the App, the HAL and the protocol are not affected.

1. Try it in the simulator first: `wt_tests` and the GUI.
2. Then flash it to the board.

The motor model of the simulator does not reflect reality. The simulator verifies the flow, not the tuning.

### Change settings (timing, range, default PID)

| Setting | File |
|---|---|
| Behaviour: target range, control period, automatic test speed, telemetry, PID defaults | `firmware-app/wt_fw_config.h` |
| Hardware: pins, PWM frequency, baud rate, LCD refresh | `firmware/WastegateFirmware/Hardware/Board.h` |

### Move to another board or driver

1. Write a new class that implements the `wtfw::Hal` interface. Example for the AVR: `AvrHal`. The interface has five functions: `millis`, `readPositionAdc`, `setMotor`, `takeEncoderSteps`, `serialWrite`.
2. In the main loop pass the serial bytes to `app.onSerialByte()` and call `app.poll()` continuously.

`firmware-app` and `protocol` are copied as they are; they use no dynamic memory, STL or exceptions.

### Another connection type on the PC side (TCP, Bluetooth, USB-HID …)

Implement the `wt::ITransport` interface. Example: `gui-qt/SerialTransport`. Pass incoming bytes to `deliver()`; `Device` does the rest.

### Change the user interface / move it to a Qt-based device

`core` does not depend on Qt. A new user interface (Qt Quick / QML, an embedded display, a command-line tool) uses the same `wt::Device` and `wt::TestSession`. Business logic must not move into the user interface.

## Verification

| What | How |
|---|---|
| Protocol + firmware logic + PC core | `wt_tests` (ctest). The simulator runs the real firmware code |
| User interface | "Simulator (no device)" in the port list |
| Firmware build | Atmel Studio (Build). The shared files are added to the project as **links** (`Shared` folder) |
| Real board | Flash the firmware and select the COM port in the GUI |
