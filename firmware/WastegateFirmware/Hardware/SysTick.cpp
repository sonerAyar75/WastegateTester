// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SysTick.cpp
 * @brief   Implementation of the SysTick time base.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "SysTick.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

static volatile uint32_t s_millis = 0;	///< Millisecond counter, incremented by the Timer2 ISR.

void SysTick::begin() {
	uint8_t sreg = SREG;
	cli();
	// Timer2 CTC (WGM21), prescaler 64: 16 MHz / 64 / 250 = 1 kHz
	TCCR2A = (1<<WGM21);
	TCCR2B = (1<<CS22);
	OCR2A = 249;
	TCNT2 = 0;
	TIMSK2 = (1<<OCIE2A);
	SREG = sreg;
}

uint32_t SysTick::millis() {
	uint32_t m;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		m = s_millis;
	}
	return m;
}

/** @brief Timer2 compare-match A interrupt: advances the millisecond counter. */
ISR(TIMER2_COMPA_vect) {
	s_millis++;
}
