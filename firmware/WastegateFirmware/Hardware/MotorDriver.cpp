// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    MotorDriver.cpp
 * @brief   Implementation of MotorDriver and its interrupt handlers.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "Board.h"
#include "MotorDriver.h"
#include "../../../protocol/wt_protocol.h"

#include <avr/interrupt.h>
#include <util/atomic.h>

MotorDriver motorDriver;

MotorDriver::MotorDriver() {
	_adcAvg = 0;
	_adcSum = 0;
	_adcCount = 0;
	_encoderSteps = 0;
	_lastClk = 1;
}

void MotorDriver::begin() {
	uint8_t sreg = SREG;
	cli();

	MOTOR_IN_DDR |= MOTOR_IN_MASK;			// IN1..IN4 outputs
	BIT_CLR(ENC_DDR, ENC_CLK_BIT);			// encoder inputs
	BIT_CLR(ENC_DDR, ENC_DT_BIT);

	initTimer1();
	initAdc();
	initEncoder();
	setOutput(WT_DRIVE_COAST, 0);

	SREG = sreg;
}

//*************************************
// Timer1 - Mode 9, phase & frequency correct PWM, TOP = OCR1A
// f = 16 MHz / (2 * 1 * PWM_TOP) = 20 kHz, output OC1B (PB6 / D12)
//*************************************
void MotorDriver::initTimer1() {
	BIT_SET(MOTOR_EN_DDR, MOTOR_EN_BIT);

	TIMSK1 = 0;
	TCCR1A = (1<<COM1B1) | (1<<WGM10);		//OC1B non-inverting
	TCCR1B = (1<<WGM13) | (1<<CS10);		//prescaler 1

	OCR1A = PWM_TOP;
	OCR1B = 0;
}

//*************************************
// ADC - free running, interrupt driven, AVcc reference, /128 (125 kHz)
// Always on, so telemetry is available while idle as well.
//*************************************
void MotorDriver::initAdc() {
	ADMUX = (1<<REFS0) | (SENSOR_ADC_CHANNEL & 0x07);			// AVcc, right adjusted
	ADCSRB = 0;												// free running, MUX5 = 0
	DIDR0 = (uint8_t)(1 << SENSOR_ADC_CHANNEL);				// digital input buffer disabled
	ADCSRA = (1<<ADEN) | (1<<ADSC) | (1<<ADATE) | (1<<ADIE)
	       | (1<<ADPS2) | (1<<ADPS1) | (1<<ADPS0);
}

void MotorDriver::initEncoder() {
	_lastClk = BIT_GET(ENC_PIN, ENC_CLK_BIT);
	EICRA |= (1<<ISC10);	//INT1: any edge
	EIFR = (1<<INTF1);
	EIMSK |= (1<<INT1);
}

//*************************************
// L298N
//   COAST : all IN LOW, PWM 0         -> motor free-wheels
//   CW    : IN1/IN3 HIGH, IN2/IN4 LOW -> position increases
//   CCW   : IN1/IN3 LOW,  IN2/IN4 HIGH
//   BRAKE : all IN HIGH, PWM 100 %    -> fast brake
//*************************************
void MotorDriver::setOutput(uint8_t drive, uint8_t pwmPercent) {
	if (pwmPercent > PWM_PERCENT_MAX) pwmPercent = PWM_PERCENT_MAX;

	uint8_t in;
	switch (drive) {
	case WT_DRIVE_CW:    in = (1<<MOTOR_IN1_BIT) | (1<<MOTOR_IN3_BIT); break;
	case WT_DRIVE_CCW:   in = (1<<MOTOR_IN2_BIT) | (1<<MOTOR_IN4_BIT); break;
	case WT_DRIVE_BRAKE: in = MOTOR_IN_MASK; break;
	default:             in = 0; pwmPercent = 0; break;		// COAST
	}

	// all four pins change at once (no shoot-through state during the transition)
	MOTOR_IN_PORT = (uint8_t)((MOTOR_IN_PORT & ~MOTOR_IN_MASK) | in);
	OCR1B = PWM_PERCENT_TO_DUTY(pwmPercent);
}

uint16_t MotorDriver::positionAdc() {
	uint16_t v;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		v = _adcAvg;
	}
	return v;
}

int8_t MotorDriver::takeEncoderSteps() {
	int8_t s;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		s = _encoderSteps;
		_encoderSteps = 0;
	}
	return s;
}

//*************************************
// ISR callbacks
//*************************************
void MotorDriver::onAdcSample(uint16_t value) {
	_adcSum += value;
	if (++_adcCount >= ADC_AVG_COUNT) {
		_adcAvg = _adcSum >> ADC_AVG_SHIFT;
		_adcSum = 0;
		_adcCount = 0;
	}
}

// Same direction logic as the first firmware
void MotorDriver::onEncoderEdge() {
	uint8_t clk = BIT_GET(ENC_PIN, ENC_CLK_BIT);
	if (clk != _lastClk) {
		uint8_t dt = BIT_GET(ENC_PIN, ENC_DT_BIT);
		int8_t s = _encoderSteps + ((dt == clk) ? -1 : 1);
		if (s > 100) s = 100;
		if (s < -100) s = -100;
		_encoderSteps = s;
		_lastClk = clk;
	}
}

/** @brief ADC conversion complete: pass the sample to the motor driver. */
ISR(ADC_vect) {
	motorDriver.onAdcSample(ADC);	// ADCL is read before ADCH (the compiler keeps the order)
}

/** @brief External interrupt INT1 (encoder CLK edge). */
ISR(INT1_vect) {
	motorDriver.onEncoderEdge();
}
