// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    CxxSupport.cpp
 * @brief   Part of the C++ runtime that avr-libc does not provide.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * This used to come from abi.cpp of the Arduino core. The compiler
 * references __cxa_pure_virtual() for classes with pure virtual functions
 * (wtfw::Hal); it is never called in normal operation.
 */

#include <avr/interrupt.h>

/**
 * @brief Called if a pure virtual function is invoked; halts the CPU with interrupts disabled.
 */
extern "C" void __cxa_pure_virtual() {
	cli();
	for (;;) {}
}
