# Contributing

Thank you for your interest in WastegateTester. Bug reports, questions and
pull requests are welcome.

## Reporting issues

Please include:
- what you did and what you expected,
- firmware version (LCD start-up screen or the INFO line in the GUI),
- operating system, Qt version and compiler for PC-side problems,
- a CSV export or the GUI log, if relevant.

## Development setup

| Part | Tools |
|---|---|
| PC core, tests, GUI | CMake 3.16+, C++17 compiler, Qt 6.2+ (Widgets, optionally Serial Port) |
| Firmware | Atmel (Microchip) Studio 7 with avr-gcc, Arduino Mega 2560 |
| Documentation | Doxygen 1.9+, Graphviz (optional, for diagrams) |

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=<path to Qt>
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build --target docs     # API documentation in docs/api/html
```

Without Qt, configure with `-DWT_BUILD_GUI=OFF` to build only the core and the tests.

## Code guidelines

- **Keep the shared code shared.** `protocol/` must stay plain C99 and
  `firmware-app/` C++98 without dynamic memory, because both are compiled for
  the AVR as well. Hardware access from `firmware-app/` goes through `wtfw::Hal` only.
- **No Qt in `core/`.** Everything Qt-specific belongs in `gui-qt/`.
- **Document every public symbol** with Doxygen comments in English
  (`@brief`, `@param`, `@return`, ...). `doxygen Doxyfile` must finish
  without warnings.
- Every source file starts with an SPDX license line and a Doxygen file header:
  ```cpp
  // SPDX-License-Identifier: GPL-3.0-or-later
  /**
   * @file    Example.h
   * @brief   One-line description.
   * @ingroup core
   */
  ```
- Follow the style of the surrounding code (tabs in the firmware and protocol,
  4 spaces in `core/`, `gui-qt/` and `tests/`).
- User-visible GUI texts are English and wrapped in `tr()`.

## Changing behaviour

- Timing, limits and default PID gains: `firmware-app/wt_fw_config.h`.
- Control algorithm: `firmware-app/PositionController.*`.
- New serial command: follow the checklist in the `wtfw::App` class documentation
  and extend `docs/PROTOCOL.md`. Increase `WT_PROTOCOL_VERSION` for
  incompatible changes.
- Add or update a test in `tests/test_main.cpp`; the simulator runs the real
  firmware application, so most firmware logic can be tested on the PC.

## Pull requests

1. Create a branch from `main`.
2. Keep each commit focused and describe *why* in the message.
3. Make sure the PC build, `ctest` and `doxygen Doxyfile` pass without warnings,
   and that the firmware still builds in Atmel Studio.
4. Add an entry to `CHANGELOG.md` under an "Unreleased" heading.

## License

By contributing you agree that your contributions are licensed under the
GNU General Public License v3.0 or later, the license of this project.
