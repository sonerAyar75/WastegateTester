// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Uart0.h
 * @brief   USART0 (USB serial port) driver with interrupt-driven RX / TX buffers.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Replaces Arduino HardwareSerial.
 */

#ifndef UART0_H_
#define UART0_H_

#include <stdint.h>

/** @brief Interrupt-driven driver for USART0. */
namespace Uart0 {
	/** @brief Configure USART0 for 8N1 in double-speed mode and enable RX interrupts. @param baud Baud rate. */
	void begin(uint32_t baud);

	/**
	 * @brief Queue bytes for transmission.
	 *
	 * If the TX buffer is full, waits until there is space. With interrupts
	 * disabled the bytes are sent by polling, so the call cannot dead-lock.
	 * @param data Bytes to send.
	 * @param len  Number of bytes.
	 */
	void write(const uint8_t* data, uint8_t len);

	/** @brief Read one received byte. @return The byte (0..255), or -1 if none is available. */
	int read();

	/** @brief Number of RX buffer overflows (for diagnostics). @return Overflow count. */
	uint16_t rxOverflows();
}

#endif /* UART0_H_ */
