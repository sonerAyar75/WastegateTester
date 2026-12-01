// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    MotorDriver.h
 * @brief   Motor, position sensor and encoder hardware (hardware only).
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#ifndef MOTORDRIVER_H_
#define MOTORDRIVER_H_

#include <stdint.h>

/**
 * @brief Motor, sensor and encoder peripherals.
 *
 *  - Timer1 PWM (20 kHz on OC1B) and the L298N direction pins.
 *  - ADC0 in free-running mode, averaged in the interrupt.
 *  - Encoder on INT1; steps are accumulated in the interrupt.
 *
 * There is @b no PID or test logic here; that lives in the shared layer
 * (firmware-app).
 */
class MotorDriver {
public:
	/** @brief Clear the internal state; the hardware is set up by begin(). */
	MotorDriver();

	/** @brief Configure the pins, Timer1, the ADC and the encoder interrupt and release the motor. */
	void begin();

	/**
	 * @brief Set the bridge inputs and the PWM duty cycle.
	 *
	 * | drive | IN1/IN3 | IN2/IN4 | PWM | Effect |
	 * |-------|---------|---------|-----|--------|
	 * | COAST | LOW     | LOW     | 0   | motor free-wheels |
	 * | CW    | HIGH    | LOW     | p   | position increases |
	 * | CCW   | LOW     | HIGH    | p   | position decreases |
	 * | BRAKE | HIGH    | HIGH    | p   | fast brake |
	 *
	 * @param drive       #wt_drive_t value.
	 * @param pwmPercent  Duty cycle 0..100 (clamped).
	 */
	void setOutput(uint8_t drive, uint8_t pwmPercent);

	uint16_t positionAdc();		///< Averaged position ADC value, read atomically.
	int8_t takeEncoderSteps();	///< Accumulated encoder steps; read and cleared atomically.

	/**
	 * @name Interrupt callbacks
	 * Called from the ISRs only.
	 * @{
	 */
	void onAdcSample(uint16_t value);	///< Accumulate one ADC conversion result. @param value Raw 10-bit sample.
	void onEncoderEdge();				///< Decode one encoder CLK edge.
	/** @} */

private:
	void initTimer1();		///< Timer1 mode 9, 20 kHz PWM on OC1B.
	void initAdc();			///< ADC free-running with interrupt on the sensor channel.
	void initEncoder();		///< INT1 on any edge of the encoder CLK.

	volatile uint16_t _adcAvg;	///< Latest averaged ADC value.
	uint16_t _adcSum;			///< Running sum of the current averaging block.
	uint8_t  _adcCount;			///< Samples in the current averaging block.

	volatile int8_t _encoderSteps;	///< Accumulated encoder steps, limited to +/-100.
	uint8_t _lastClk;				///< Previous CLK level.
};

extern MotorDriver motorDriver;		///< The motor driver instance (used by the ISRs).

#endif /* MOTORDRIVER_H_ */
