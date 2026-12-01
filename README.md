# WastegateTester

Wastegate & Sensor Tester — **firmware + C++ core + Qt GUI** in a single repository.

Test bench for turbocharger wastegate actuators and position sensors: ATmega2560
firmware, a shared serial protocol, a Qt-free C++17 core with a simulator, and a
Qt 6 desktop application.

- **Single source:**
  - The protocol (`protocol/`) and the firmware application logic (`firmware-app/`) are compiled **from the same files** on the AVR and on the PC.
  - The simulator is not an imitation of the firmware, it **is** the firmware.
- The **core** (`core/`) is plain C++17 and does not depend on Qt. It can be reused unchanged on a Qt-based embedded device later.
- The **GUI** (`gui-qt/`) contains only display and user interaction.
- **Working without a board:** select "Simulator (no device)" in the port list.

For the layers and a "where do I change what" guide, see **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**.

![Qt GUI connected to the built-in simulator: an automatic test sweep followed by a manual test](docs/gui_simulator.png)

## Folder structure

```
WastegateTester/
├── protocol/                SHARED (C99)   frames, CRC, messages
├── firmware-app/            SHARED (C++98) App: command table, test flow, timing
│   ├── wt_fw_config.h              behaviour settings (PID, timing, ranges)
│   ├── Hal.h                       hardware interface (5 functions)
│   ├── PositionController.*        PID + drive decision
│   └── App.*
├── firmware/                AVR (Atmel Studio 7)
│   ├── WastegateFirmware.atsln
│   └── WastegateFirmware/
│       ├── Hardware/   Board.h (pins), AvrHal, MotorDriver, SysTick, Uart0, Lcd
│       └── Menu/       LCD menu and test screens
├── core/                    PC (C++17): Device, TestSession, SimulatedDevice
├── gui-qt/                  Qt 6 Widgets GUI
├── tests/                   tests of the core and the firmware logic
├── docs/                    ARCHITECTURE.md, PROTOCOL.md, doxygen/ (API documentation main page)
├── Doxyfile                 Doxygen configuration
├── LICENSE                  GPL-3.0
├── THIRD_PARTY_NOTICES.md   third-party software and licenses
├── CONTRIBUTING.md · CHANGELOG.md
└── .github/workflows/       CI (build, tests, documentation) and GitHub Pages
```

## PC side — building

### Requirements

- **Qt 6.2 or later** with the Widgets module.
- The **Qt Serial Port** module (*Maintenance Tool → Qt 6.x → Additional Libraries*).
  - Without it the project still builds, but the GUI offers only the Simulator.
- **CMake 3.16 or later**.
- **Compiler:** MinGW or MSVC on Windows, GCC or Clang on Linux.

### With Qt Creator

1. Open `CMakeLists.txt`.
2. Select a kit.
3. Build and run with **Ctrl+R**.

### From the command line

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/mingw_64
cmake --build build
ctest --test-dir build
```

Options:
- `-DWT_BUILD_GUI=OFF`: build only the core and the tests.
- `-DWT_BUILD_TESTS=OFF`: do not build the tests.
- `-DWT_BUILD_DOCS=OFF`: do not add the `docs` target.

## Firmware — building and flashing

1. Open `firmware/WastegateFirmware.atsln` in **Atmel Studio 7**.
2. The shared files appear in the **Shared** folder in *Solution Explorer*. They are **links** to the `protocol/` and `firmware-app/` folders, not copies. Keep the folder structure intact: `firmware/` and these two folders must stay in the same parent folder.
3. **Build**. Expected size: about 12.5–13 KB flash (5 %), about 750 B RAM (9 %).
4. Flash the board with your usual method.
   - Flashing is not possible while the GUI holds the serial port open; press **Disconnect** in the GUI first.

The previous firmware (`dc_positioning_2560`) is kept in the Git history of this repository: tags `step-01`, `step-02` and `step-03`. The new firmware uses the pins and the hardware layout of `step-03` unchanged.

**The Arduino library is not used.** The hardware is accessed directly through registers:

| File | Task | Replaces |
|---|---|---|
| `Hardware/Board.h` | Pins as AVR port/bit pairs (with the board labels: D12, A9 …) | `pins_arduino.h`, `pinMode` |
| `Hardware/Uart0.*` | USART0 with interrupt-driven RX (64 B) / TX (128 B) buffers | `HardwareSerial` (`Serial`) |
| `Hardware/Lcd.*` | HD44780, 4-bit, write-only | `LiquidCrystal` + `Print` |
| `Hardware/MotorDriver.*` | Timer1 PWM, ADC (free running), INT1 encoder, L298N | `digitalWrite`, `adc.*` |
| `Hardware/SysTick.*` | 1 ms time base on Timer2 | `millis()` |
| `Hardware/CxxSupport.cpp` | `__cxa_pure_virtual` | Arduino `abi.cpp` |

`F_CPU` is defined in `Board.h`, and this file is included before `util/delay.h`.

### What changed in firmware 2.0 (compared with 1.56)

| Topic | Before | Now |
|---|---|---|
| Control | Embedded in the LCD menu | In the shared `App` layer; the LCD and the PC see and control the **same** test |
| Serial port | None | 115200 baud, [protocol v1](docs/PROTOCOL.md), telemetry every 50 ms |
| Control loop | As fast as the main loop (including LCD writes) | **Fixed 2 ms** (SysTick, Timer2) |
| LCD | Raw numbers | Labelled target / position / PWM / sensor V; refreshed every 150 ms |
| ADC and encoder | Active only during a test | Always active; telemetry arrives while idle too. The encoder changes the target only in the manual and sensor tests |
| Parking | Blocking loop | Non-blocking; the LCD and the serial port keep working meanwhile |
| End of the automatic test | INs LOW, EN HIGH | INs HIGH, PWM 100 %. Both are a fast brake on the L298N |

⚠️ Because the timing of the control loop changed, **the PID values must be reviewed on the board**.
- The defaults are in `firmware-app/wt_fw_config.h`.
- The values can be changed live in the **PID** panel of the GUI.

## Usage

1. **Connection:**
   - When the board is plugged in, its COM port appears in the list by itself; there is no need to press "Refresh".
   - Select the port and press **Connect**.
   - The Mega resets when the port is opened; the link comes up within 1–2 seconds.
2. **Starting a test:** start with **Manual / Automatic / Sensor**, stop with **Stop**. A test can also be started from the LCD menu; the GUI sees that as well.
3. **Target:** in the manual and sensor tests the target is set with the slider in the GUI **or** with the encoder on the board.
4. **Result:**
   - Statistics are shown when the test ends.
   - **PASS/FAIL** is evaluated for the automatic test only.
   - **Save as CSV** exports all measurements.

## Status

| Part | Status |
|---|---|
| Protocol (C) | ✅ Builds on the AVR and the PC |
| Shared firmware layer | ✅ Builds on the AVR (C++98) and the PC; the simulator runs it |
| AVR firmware 2.0 | ✅ Builds in Atmel Studio; no Arduino library (12.5 KB / 750 B). Tried in the simavr emulator with the serial port, LCD, buttons and encoder. ⏳ **Not yet tried on the board** |
| Core | ✅ 16 tests / 77 checks |
| Qt GUI | ✅ Built on Windows (Qt 6.11.1 MinGW) and run with the simulator |
| Serial link (QSerialPort ↔ firmware code) | ✅ Tested end to end with a virtual serial port pair: 0 CRC errors |

## Known issues

These come from the control logic carried over unchanged from the first firmware:

1. **±10 % dead band.**
   - The error is computed as `(position − target) / 2` and multiplied by `Kp = 5`.
   - As long as the control output stays below 25 (the brake band), the motor brakes.
   - The P term brings the motor only to within about 10 % of the target; the I term closes the rest slowly.
2. **Parking may not move the motor all the way down.** The target is ramped down to 20 % and the motor is released; because of the dead band the motor can stop on the way.
3. **No integral limit (anti-windup).**

Where to fix: `firmware-app/PositionController.cpp`. This single change applies both on the board and in the simulator.

## Related

- Previous firmware: Git tag `step-03` (`git checkout step-03`)
- Pin map: `DONANIM_REFERANS.md` at tag `step-03` (`git show step-03:DONANIM_REFERANS.md`, Turkish); the pins did not change. Current definitions: `firmware/WastegateFirmware/Hardware/Board.h`
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) · [docs/PROTOCOL.md](docs/PROTOCOL.md)
- [CHANGELOG.md](CHANGELOG.md) · [CONTRIBUTING.md](CONTRIBUTING.md)

## Documentation

All source code is documented with English **Doxygen** comments (files, classes, functions, macros, protocol messages).

```bash
doxygen Doxyfile                    # from the repository root
# or
cmake --build build --target docs   # if CMake found Doxygen
```

Output: `docs/api/html/index.html` (not tracked by Git). **Graphviz** is needed for the class and include diagrams; without it Doxygen prints a warning and skips the diagrams.

- Windows: after installing [Doxygen](https://www.doxygen.nl/download.html) and [Graphviz](https://graphviz.org/download/), make sure `dot` is on the PATH.
- On GitHub, `.github/workflows/docs.yml` publishes the documentation to **GitHub Pages** on every push to `main`. One-time setup: *Settings → Pages → Source: GitHub Actions*.
- `.github/workflows/ci.yml` builds the core and the Qt GUI, runs the tests, builds the firmware with avr-gcc (the `.hex` file can be downloaded as an artifact) and checks that Doxygen runs without warnings.

## License

Copyright (C) 2024-2026 Soner Ayar

This project is licensed under the **GNU General Public License v3.0 or later** (GPL-3.0-or-later); full text: [LICENSE](LICENSE). In short: you may use, modify and distribute the code, but if you distribute a modified version (including firmware flashed onto a device), you must also release its source code under the same license.

Third-party software used by the project (Qt, avr-libc, the Arduino core in the old versions) and their licenses: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
