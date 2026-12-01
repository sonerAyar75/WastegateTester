// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    PositionController.cpp
 * @brief   Implementation of wtfw::PositionController.
 * @ingroup firmware_app
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "PositionController.h"
#include "wt_fw_config.h"
#include "../protocol/wt_protocol.h"

#include <math.h>

namespace wtfw {

PositionController::PositionController() {
	m_gains.kp = WT_FW_PID_KP;
	m_gains.ki = WT_FW_PID_KI;
	m_gains.kd = WT_FW_PID_KD;
	reset();
}

void PositionController::reset() {
	m_previousError = 0;
	m_errorIntegral = 0;
	m_control = 0;
}

void PositionController::update(float positionPct, float targetPct, uint8_t* drive, uint8_t* pwmPercent) {
	const float deltaTime = WT_FW_PID_DELTA_TIME;

	// PID terms with a fixed time step (same as the original firmware)
	const float error = (positionPct - targetPct) / 2;
	const float edot = (error - m_previousError) / deltaTime;
	m_previousError = error;
	m_errorIntegral += error * deltaTime;

	m_control = m_gains.kp * error + m_gains.kd * edot + m_gains.ki * m_errorIntegral;

	// Direction: a negative control signal raises the position (CW).
	// Inside the dead band the motor is braked at full duty.
	if (m_control < -WT_FW_BRAKE_LIMIT)      *drive = WT_DRIVE_CW;
	else if (m_control > WT_FW_BRAKE_LIMIT)  *drive = WT_DRIVE_CCW;
	else                                     *drive = WT_DRIVE_BRAKE;

	int pwm = (int)fabs(m_control);
	if (pwm > WT_FW_PWM_MAX) pwm = WT_FW_PWM_MAX;
	if (*drive == WT_DRIVE_BRAKE) pwm = WT_FW_PWM_MAX;
	*pwmPercent = (uint8_t)pwm;
}

} /* namespace wtfw */
