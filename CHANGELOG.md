# Changelog

All notable changes to this project are documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Firmware versions are the ones shown on the LCD start-up screen.

## [2.0.0] - 2026-12-01

Firmware 2.0, protocol v1. The project was rewritten as **WastegateTester**.

### Added
- Framed serial protocol (`protocol/`, C99) shared by the firmware and the PC:
  CRC-16/CCITT-FALSE, streaming parser, ACK / INFO / TELEMETRY / STATE / PID messages.
- Hardware-independent application layer (`firmware-app/`, C++98) with a
  command table, test flow (IDLE / RUNNING / PARKING) and fixed 2 ms control loop.
  The same code runs on the board and in the PC simulator.
- PC core library (`core/`, C++17, no Qt): `wt::Device`, `wt::TestSession`
  (statistics, PASS/FAIL, CSV export) and `wt::SimulatedDevice`.
- Qt 6 desktop application (`gui-qt/`) with live plot, PID editor and CSV export.
- Unit and integration tests (`tests/`, 16 tests).
- English Doxygen documentation for all sources, `Doxyfile` and a CMake `docs` target.
- GPL-3.0-or-later license, third-party notices, contributing guide and this changelog.
- English user interface: Qt GUI, LCD menus and test screens, PASS/FAIL reasons,
  test output and documentation (`docs/ARCHITECTURE.md`, `docs/PROTOCOL.md`).
- GitHub Actions workflows for build/test and for publishing the API documentation.

### Changed
- The firmware no longer uses the Arduino core: register-level drivers for
  UART0, Timer2 SysTick, the HD44780 LCD and the motor driver (Timer1 PWM,
  free-running ADC, INT1 encoder).
- ADC and encoder are always active, so telemetry is available while idle;
  the encoder changes the target only in manual and sensor tests.
- Parking no longer blocks the main loop.
- At the end of the automatic test both bridge inputs are driven high with
  100 % PWM (fast brake).
- The LCD test screens show labelled values and refresh every 150 ms.

### Known issues
- About +/-10 % dead band of the inherited PID: the P term alone stops inside
  the brake band and the I term closes the rest slowly.
- Parking may leave the actuator above the lowest position because of the dead band.
- No integral anti-windup.

## [step-03] - Firmware 1.56

### Added
- Motor driver class and `Board.h` pin map.
- Proteus simulation project and hardware reference (`DONANIM_REFERANS.md`).

### Changed
- Menu pages simplified.

## [step-02] - Firmware 1.56

### Added
- Menu framework (`Item`, `Page`, `Manager`) driven by Timer5 button polling,
  with manual, automatic and sensor test screens.

### Changed
- Arduino core moved to `include/`, drivers to `Hardware/`.
- LiquidCrystal: the 50 ms power-on delay is split into 5 x 10 ms because
  `delayMicroseconds()` is limited to about 16 ms.

## [step-01]

### Added
- First version: DC motor positioning on the ATmega2560 with a bundled
  Arduino core, LCD (LiquidCrystal), ADC and GPIO helpers.

[2.0.0]: ../../compare/step-03...v2.0.0
[step-03]: ../../compare/step-02...step-03
[step-02]: ../../compare/step-01...step-02
[step-01]: ../../tree/step-01
