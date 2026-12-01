# Third-Party Notices

WastegateTester is licensed under the GNU General Public License v3.0 or later
(see [LICENSE](LICENSE)). This file lists the third-party software that the
project contains, links against or uses to build, and the license of each.

## 1. Software the project depends on

These components are **not** included in this repository. They are installed
separately and are used under their own licenses.

| Component | Used by | License | Notes |
|---|---|---|---|
| [Qt 6](https://www.qt.io/) (Qt Core, Qt Gui, Qt Widgets, Qt Serial Port) | `gui-qt/` | LGPL-3.0 (or GPL / commercial) | Linked dynamically. When you distribute the GUI with Qt libraries, follow the LGPL-3.0 obligations: provide the Qt license text and allow users to replace the Qt libraries. |
| [avr-libc](https://github.com/avrdudes/avr-libc) | `firmware/` | Modified BSD license | Standard C library and device headers of the AVR toolchain. |
| AVR-GCC / Atmel (Microchip) Studio 7 and the ATmega device pack | `firmware/` | GPL (compiler), Microchip license (IDE, device pack) | Build tools only; their licenses do not apply to the compiled firmware. The GCC Runtime Library Exception covers libgcc. |
| C and C++ standard libraries of the PC compiler (GCC/MinGW, MSVC) | `core/`, `gui-qt/`, `tests/` | Compiler-specific (e.g. GCC Runtime Library Exception) | |
| [CMake](https://cmake.org/) | build | BSD-3-Clause | Build tool only. |
| [Doxygen](https://www.doxygen.nl/) and [Graphviz](https://graphviz.org/) | `docs/` | GPL-2.0 (Doxygen), EPL-1.0 (Graphviz) | Documentation tools only; the generated documentation is not covered by their licenses. |

## 2. Third-party code in the Git history

The early versions of the firmware (tags `step-01`, `step-02` and `step-03`,
folder `dc_positioning_2560/`) contain a copy of parts of the **Arduino AVR
core** and the **Arduino LiquidCrystal library**. The current firmware
(`firmware/`) no longer uses or contains this code: it was replaced by
register-level drivers written for this project.

| Files (in the old versions) | Origin | Copyright | License |
|---|---|---|---|
| `Arduino.h`, `binary.h`, `pins_arduino.h`, `wiring*.c`, `wiring_private.h`, `hooks.c`, `abi.cpp`, `WCharacter.h`, `WString.*`, `Print.*`, `Printable.h`, `Stream.*`, `HardwareSerial*.*`, `Client.h`, `IPAddress.*`, `USBAPI.h` | [Arduino AVR core](https://github.com/arduino/ArduinoCore-avr) | (c) 2005-2014 Arduino Team / Arduino LLC, David A. Mellis, Nicholas Zambetti, Hernando Barragan, Adrian McEwen | LGPL-2.1-or-later |
| `CDC.cpp` | Arduino AVR core | (c) 2011 Peter Barrett | ISC-style permissive license (see the file header) |
| `LiquidCrystal.cpp`, `LiquidCrystal.h` (modified) | [Arduino LiquidCrystal library](https://github.com/arduino-libraries/LiquidCrystal) | (c) 2006-2008 Hans-Christoph Steiner, (c) 2010 Arduino LLC | LGPL-2.1-or-later |

The full text of the GNU Lesser General Public License v2.1 is in
[LICENSES/LGPL-2.1.txt](LICENSES/LGPL-2.1.txt). Each file keeps its original
copyright and license header.

## 3. Algorithms and specifications

- **CRC-16/CCITT-FALSE** (polynomial 0x1021, initial value 0xFFFF) in
  `protocol/wt_protocol.c` is an independent implementation of a public,
  unpatented algorithm.
- The **HD44780** LCD initialization sequence in
  `firmware/WastegateFirmware/Hardware/Lcd.cpp` follows the Hitachi datasheet.
- Register names and bit definitions of the **ATmega2560** come from the
  avr-libc device headers and the Microchip datasheet.
