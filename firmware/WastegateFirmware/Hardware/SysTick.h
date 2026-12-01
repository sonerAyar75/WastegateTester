// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SysTick.h
 * @brief   1 ms time base on Timer2.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Used for all application timing (control loop, telemetry, LCD refresh).
 */

#ifndef SYSTICK_H_
#define SYSTICK_H_

#include <stdint.h>

/** @brief Millisecond system tick driven by the Timer2 compare-match interrupt. */
namespace SysTick {
	void begin();			///< Start Timer2 in CTC mode at 1 kHz.
	uint32_t millis();		///< Milliseconds since begin(); read atomically.
}

#endif /* SYSTICK_H_ */
