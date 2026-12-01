// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Uart0.cpp
 * @brief   Implementation of the USART0 driver.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "Board.h"
#include "Uart0.h"

#include <avr/interrupt.h>
#include <util/atomic.h>

/** @name Ring buffer sizes
 * Sizes must be powers of two (indices are wrapped by masking).
 * @{ */
#define RX_SIZE		64				///< RX buffer size, bytes.
#define TX_SIZE		128				///< TX buffer size, bytes.
#define RX_MASK		(RX_SIZE - 1)	///< RX index mask.
#define TX_MASK		(TX_SIZE - 1)	///< TX index mask.
/** @} */

static volatile uint8_t s_rx[RX_SIZE];		///< RX ring buffer.
static volatile uint8_t s_rxHead = 0;	///< RX write index (written by the ISR).
static volatile uint8_t s_rxTail = 0;	///< RX read index (main loop).
static volatile uint16_t s_rxOverflows = 0;	///< Bytes dropped because the RX buffer was full.

static volatile uint8_t s_tx[TX_SIZE];		///< TX ring buffer.
static volatile uint8_t s_txHead = 0;	///< TX write index (main loop).
static volatile uint8_t s_txTail = 0;	///< TX read index (read by the ISR).

void Uart0::begin(uint32_t baud) {
	// With U2X0: UBRR = F_CPU / (8 * baud) - 1, rounded
	// 115200 baud -> UBRR = 16 (2.1 % error, same as Arduino)
	uint16_t ubrr = (uint16_t)((F_CPU / 4 / baud - 1) / 2);

	uint8_t sreg = SREG;
	cli();
	UCSR0A = (1<<U2X0);
	UBRR0 = ubrr;
	UCSR0C = (1<<UCSZ01) | (1<<UCSZ00);				// 8N1
	UCSR0B = (1<<RXEN0) | (1<<TXEN0) | (1<<RXCIE0);
	s_rxHead = s_rxTail = 0;
	s_txHead = s_txTail = 0;
	SREG = sreg;
}

void Uart0::write(const uint8_t* data, uint8_t len) {
	for (uint8_t i = 0; i < len; ++i) {
		uint8_t next = (uint8_t)((s_txHead + 1) & TX_MASK);
		while (next == s_txTail) {
			// buffer full: with interrupts disabled, send the data ourselves
			if (!(SREG & (1<<SREG_I)) && (UCSR0A & (1<<UDRE0))) {
				UDR0 = s_tx[s_txTail];
				s_txTail = (uint8_t)((s_txTail + 1) & TX_MASK);
			}
		}
		s_tx[s_txHead] = data[i];
		s_txHead = next;
		// the UDRE interrupt also changes UCSR0B and |= is not a single instruction -> atomic
		ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
			UCSR0B |= (1<<UDRIE0);
		}
	}
}

int Uart0::read() {
	if (s_rxHead == s_rxTail) return -1;
	uint8_t b = s_rx[s_rxTail];
	s_rxTail = (uint8_t)((s_rxTail + 1) & RX_MASK);
	return b;
}

uint16_t Uart0::rxOverflows() {
	uint16_t v;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		v = s_rxOverflows;
	}
	return v;
}

/** @brief USART0 receive complete: store the byte or count an overflow. */
ISR(USART0_RX_vect) {
	uint8_t b = UDR0;
	uint8_t next = (uint8_t)((s_rxHead + 1) & RX_MASK);
	if (next != s_rxTail) {
		s_rx[s_rxHead] = b;
		s_rxHead = next;
	} else {
		s_rxOverflows++;
	}
}

/** @brief USART0 data register empty: send the next queued byte. */
ISR(USART0_UDRE_vect) {
	if (s_txHead == s_txTail) {
		UCSR0B &= ~(1<<UDRIE0);		// nothing left to send
		return;
	}
	UDR0 = s_tx[s_txTail];
	s_txTail = (uint8_t)((s_txTail + 1) & TX_MASK);
}
