// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Board.h
 * @brief   Pin and peripheral definitions of the Arduino Mega 2560 board, all in one place.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * The Arduino library is @b not used: pins are defined directly as AVR
 * port/bit pairs. The "Dxx" / "Axx" labels in the comments are the Arduino
 * pin names printed on the board, for wiring.
 *
 * Behaviour settings (PID, timing, target range) are @b not here; see
 * ../../firmware-app/wt_fw_config.h.
 */

#ifndef BOARD_H_
#define BOARD_H_

#ifndef F_CPU
#define F_CPU	16000000UL		///< CPU clock frequency in Hz.
#endif

#include <avr/io.h>
#include <stdint.h>

/**
 * @name Bit helpers
 * @note PORTH/J/K are in the extended I/O space, where |= and &= are not
 *       atomic. Only the main loop changes outputs on these ports;
 *       interrupts only read them.
 * @{
 */
#define BIT_SET(reg, bit)	((reg) |= (uint8_t)(1u << (bit)))	///< Set @p bit in @p reg.
#define BIT_CLR(reg, bit)	((reg) &= (uint8_t)~(1u << (bit)))	///< Clear @p bit in @p reg.
#define BIT_GET(reg, bit)	(((reg) >> (bit)) & 1u)				///< Read @p bit of @p reg (0 or 1).
/** @} */

/**
 * @name Serial port (UART0 = USB)
 * @{
 */
#define SERIAL_BAUD		115200UL	///< UART0 baud rate.
/** @} */

/**
 * @name Buttons
 * Active HIGH; external pull-down resistors are required.
 * @{
 */
#define BTN_LEFT_PIN	PINJ		///< Left button input register (D14 - PJ1).
#define BTN_LEFT_DDR	DDRJ		///< Left button direction register.
#define BTN_LEFT_BIT	1			///< Left button bit.

#define BTN_UP_PIN		PINJ		///< Up button input register (D15 - PJ0).
#define BTN_UP_DDR		DDRJ		///< Up button direction register.
#define BTN_UP_BIT		0			///< Up button bit.

#define BTN_DOWN_PIN	PINH		///< Down button input register (D16 - PH1).
#define BTN_DOWN_DDR	DDRH		///< Down button direction register.
#define BTN_DOWN_BIT	1			///< Down button bit.

#define BTN_RIGHT_PIN	PINH		///< Right button input register (D17 - PH0).
#define BTN_RIGHT_DDR	DDRH		///< Right button direction register.
#define BTN_RIGHT_BIT	0			///< Right button bit.
/** @} */

/**
 * @name L298N motor driver
 * Both bridges are used in parallel (IN1 = IN3, IN2 = IN4); all inputs are on PORTK.
 * @{
 */
#define MOTOR_IN_PORT	PORTK		///< Port of the IN1..IN4 pins.
#define MOTOR_IN_DDR	DDRK		///< Direction register of the IN1..IN4 pins.
#define MOTOR_IN1_BIT	1			///< IN1 (A9  - PK1).
#define MOTOR_IN2_BIT	2			///< IN2 (A10 - PK2).
#define MOTOR_IN3_BIT	3			///< IN3 (A11 - PK3).
#define MOTOR_IN4_BIT	4			///< IN4 (A12 - PK4).
#define MOTOR_IN_MASK	((1<<MOTOR_IN1_BIT)|(1<<MOTOR_IN2_BIT)|(1<<MOTOR_IN3_BIT)|(1<<MOTOR_IN4_BIT))	///< Mask of all IN pins.

#define MOTOR_EN_DDR	DDRB		///< Direction register of the enable pin (D12 - PB6 / OC1B, drives ENA + ENB).
#define MOTOR_EN_BIT	6			///< Enable pin bit.
/** @} */

/**
 * @name Position sensor
 * @{
 */
#define SENSOR_ADC_CHANNEL	0		///< ADC channel of the position sensor (A0 - PF0 / ADC0).
/** @} */

/**
 * @name Rotary encoder
 * CLK is connected to external interrupt INT1.
 * @{
 */
#define ENC_PIN			PIND		///< Encoder input register.
#define ENC_DDR			DDRD		///< Encoder direction register.
#define ENC_CLK_BIT		1			///< CLK (D20 - PD1 / INT1).
#define ENC_DT_BIT		2			///< DT  (D19 - PD2).
/** @} */

/**
 * @name LCD 20x4
 * HD44780 controller in 4-bit mode, RW tied to GND.
 * @{
 */
#define LCD_RS_PORT		PORTH		///< RS port (D6 - PH3).
#define LCD_RS_DDR		DDRH		///< RS direction register.
#define LCD_RS_BIT		3			///< RS bit.

#define LCD_E_PORT		PORTE		///< E port (D5 - PE3).
#define LCD_E_DDR		DDRE		///< E direction register.
#define LCD_E_BIT		3			///< E bit.

#define LCD_D4_PORT		PORTH		///< D4 port (D7 - PH4).
#define LCD_D4_DDR		DDRH		///< D4 direction register.
#define LCD_D4_BIT		4			///< D4 bit.

#define LCD_D5_PORT		PORTH		///< D5 port (D8 - PH5).
#define LCD_D5_DDR		DDRH		///< D5 direction register.
#define LCD_D5_BIT		5			///< D5 bit.

#define LCD_D6_PORT		PORTH		///< D6 port (D9 - PH6).
#define LCD_D6_DDR		DDRH		///< D6 direction register.
#define LCD_D6_BIT		6			///< D6 bit.

#define LCD_D7_PORT		PORTB		///< D7 port (D10 - PB4).
#define LCD_D7_DDR		DDRB		///< D7 direction register.
#define LCD_D7_BIT		4			///< D7 bit.

#define LCD_COLS		20			///< Number of LCD columns.
#define LCD_ROWS		4			///< Number of LCD rows.

#define LCD_REFRESH_MS	150			///< Test screen refresh period, ms (kept long so the control loop is not slowed down).
/** @} */

/**
 * @name PWM
 * Timer1 mode 9 (phase and frequency correct), prescaler 1:
 * f = F_CPU / (2 * TOP), so TOP = F_CPU / (2 * f).
 * @{
 */
#define PWM_FREQ_HZ		20000UL		///< Motor PWM frequency, Hz.
#define PWM_TOP			((uint16_t)(F_CPU / (2UL * PWM_FREQ_HZ)))	///< Timer1 TOP value (= 400 at 16 MHz).
#define PWM_PERCENT_MAX	100			///< Duty cycle that corresponds to PWM_TOP.
#define PWM_PERCENT_TO_DUTY(p)	((uint16_t)(((uint32_t)(p) * PWM_TOP) / PWM_PERCENT_MAX))	///< Convert a duty cycle in percent to a compare value.
/** @} */

/**
 * @name ADC averaging
 * @{
 */
#define ADC_AVG_SHIFT	4						///< log2 of the number of samples averaged per published value.
#define ADC_AVG_COUNT	(1<<ADC_AVG_SHIFT)		///< Samples averaged per published value (a power of two).
/** @} */

#endif /* BOARD_H_ */
