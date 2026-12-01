// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Hal.h
 * @brief   Hardware Abstraction Layer interface used by the application.
 * @ingroup firmware_app
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Written in C++98 so that it builds with Atmel Studio 7 / avr-gcc 5.4.
 */

#ifndef WT_FW_HAL_H_
#define WT_FW_HAL_H_

#include <stdint.h>

/** @brief Firmware application layer (shared by the AVR firmware and the PC simulator). */
namespace wtfw {

/**
 * @brief Abstract hardware interface of the application.
 *
 * wtfw::App accesses the hardware only through this interface, so the same
 * application code runs:
 *  - on the AVR, with @c AvrHal (firmware/WastegateFirmware/Hardware/AvrHal.*),
 *  - on the PC, with the simulator HAL inside wt::SimulatedDevice,
 *  - on any other board, with a new implementation of this class.
 */
class Hal {
public:

	/**
	 * @brief  Monotonic time.
	 * @return Milliseconds since start-up.
	 */
	virtual uint32_t millis() = 0;

	/**
	 * @brief  Read the position sensor.
	 * @return Averaged ADC value of the position sensor, 0..1023.
	 */
	virtual uint16_t readPositionAdc() = 0;

	/**
	 * @brief Drive the motor.
	 * @param drive       Drive state, see #wt_drive_t (COAST / CW / CCW / BRAKE).
	 * @param pwmPercent  Duty cycle 0..100; ignored for COAST.
	 */
	virtual void setMotor(uint8_t drive, uint8_t pwmPercent) = 0;

	/**
	 * @brief  Fetch and clear the accumulated encoder steps.
	 *
	 * The counter is read and reset atomically.
	 * @return Signed number of steps since the previous call.
	 */
	virtual int8_t takeEncoderSteps() = 0;

	/**
	 * @brief Write bytes to the serial port.
	 *
	 * Implementations must not block, or block only briefly.
	 * @param data  Bytes to send.
	 * @param len   Number of bytes.
	 */
	virtual void serialWrite(const uint8_t* data, uint8_t len) = 0;

protected:
	/**
	 * @brief Protected, non-virtual destructor.
	 *
	 * Objects cannot be deleted through a Hal pointer, so the AVR build needs
	 * no @c operator @c delete (no dynamic memory is used).
	 */
	~Hal() {}
};

} /* namespace wtfw */

#endif /* WT_FW_HAL_H_ */
