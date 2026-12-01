// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    wt_fw_config.h
 * @brief   Compile-time configuration of the firmware application layer.
 * @ingroup firmware_app
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * This file is used unchanged by the AVR firmware and by the PC simulator.
 * Look here first when a behaviour of the device needs to be changed.
 */

#ifndef WT_FW_CONFIG_H_
#define WT_FW_CONFIG_H_

/**
 * @name Firmware version
 * Reported to the PC in #WT_MSG_INFO.
 * @{
 */
#define WT_FW_VERSION_MAJOR		2	/**< Major version. */
#define WT_FW_VERSION_MINOR		0	/**< Minor version. */
#define WT_FW_VERSION_BUILD		1	/**< Build number. */
/** @} */

/**
 * @brief Motor PWM frequency in kHz.
 *
 * Informational only (reported in #WT_MSG_INFO); the actual timer setup is
 * done in the HAL.
 */
#define WT_FW_PWM_FREQ_KHZ		20

/**
 * @name Target range in percent
 * Encoder input and #WT_CMD_SET_TARGET are clamped to this range.
 * @{
 */
#define WT_FW_TARGET_MIN		20	/**< Lowest target position, %. */
#define WT_FW_TARGET_MAX		95	/**< Highest target position, %. */
#define WT_FW_TARGET_MID		(WT_FW_TARGET_MIN + (WT_FW_TARGET_MAX - WT_FW_TARGET_MIN) / 2)	/**< Middle of the target range, %. */
/** @} */

/**
 * @name Measured position clamp in percent
 * The position computed from the ADC is limited to this range.
 * @{
 */
#define WT_FW_POSITION_CLAMP_MIN	5	/**< Lower clamp of the measured position, %. */
#define WT_FW_POSITION_CLAMP_MAX	95	/**< Upper clamp of the measured position, %. */
/** @} */

/**
 * @name ADC
 * @{
 */
#define WT_FW_ADC_FULL_SCALE	1024	/**< Number of ADC codes (10-bit converter). */
#define WT_FW_ADC_VREF_MV		5000	/**< ADC reference voltage (AVcc) in millivolts. */
/** @} */

/**
 * @name PID controller defaults
 * Initial values taken from the original Hardware/Motor.cpp.
 * @{
 */
#define WT_FW_PID_KP			5.0f		/**< Default proportional gain. */
#define WT_FW_PID_KI			0.00036f	/**< Default integral gain. */
#define WT_FW_PID_KD			0.00012f	/**< Default derivative gain. */
#define WT_FW_PID_DELTA_TIME	10.0f		/**< Fixed time step assumed by the PID (as in the original code). */
#define WT_FW_BRAKE_LIMIT		25.0f		/**< |control| at or below this value applies the brake. */
#define WT_FW_PWM_MAX			100			/**< Maximum PWM duty cycle, %. */
/** @} */

/**
 * @name Timing in milliseconds
 * @{
 */
#define WT_FW_CONTROL_PERIOD_MS		2		/**< Position control loop period. */
#define WT_FW_AUTO_STEP_MS			20		/**< Automatic test: the target moves 1 % per step. */
#define WT_FW_PARK_STEP_MS			5		/**< Parking: the target moves down 1 % per step. */
#define WT_FW_TELEMETRY_DEFAULT_MS	50		/**< Default telemetry period. */
#define WT_FW_TELEMETRY_MIN_MS		10		/**< Shortest accepted telemetry period. */
#define WT_FW_TELEMETRY_MAX_MS		1000	/**< Longest accepted telemetry period. */
/** @} */

/** @brief Target change in percent per encoder step. */
#define WT_FW_ENCODER_STEP_PCT	1

#endif /* WT_FW_CONFIG_H_ */
