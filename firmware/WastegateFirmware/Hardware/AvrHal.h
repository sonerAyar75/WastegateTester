// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    AvrHal.h
 * @brief   wtfw::Hal implementation for the Arduino Mega 2560 board.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#ifndef AVRHAL_H_
#define AVRHAL_H_

#include "../../../firmware-app/Hal.h"

/**
 * @brief Connects the shared application layer (wtfw::App) to the Arduino Mega 2560.
 *
 * For another board or motor driver only a class like this one has to be
 * written; the App, the PID controller and the protocol stay unchanged.
 */
class AvrHal : public wtfw::Hal {
public:
	/** @brief Initialize SysTick, the motor driver and UART0. Call once before use. */
	void begin();

	uint32_t millis();												/**< @copydoc wtfw::Hal::millis() */
	uint16_t readPositionAdc();										/**< @copydoc wtfw::Hal::readPositionAdc() */
	void setMotor(uint8_t drive, uint8_t pwmPercent);				/**< @copydoc wtfw::Hal::setMotor() */
	int8_t takeEncoderSteps();										/**< @copydoc wtfw::Hal::takeEncoderSteps() */
	void serialWrite(const uint8_t* data, uint8_t len);				/**< @copydoc wtfw::Hal::serialWrite() */

	/**
	 * @brief  Read one received serial byte (used by the main loop to feed the App).
	 * @return The byte (0..255), or -1 if none is available.
	 */
	int serialRead();
};

#endif /* AVRHAL_H_ */
