// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    PositionController.h
 * @brief   Position PID controller and drive decision.
 * @ingroup firmware_app
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#ifndef WT_FW_POSITION_CONTROLLER_H_
#define WT_FW_POSITION_CONTROLLER_H_

#include <stdint.h>

namespace wtfw {

/** @brief PID gains of the position controller. */
struct Gains {
	float kp;	/**< Proportional gain. */
	float ki;	/**< Integral gain. */
	float kd;	/**< Derivative gain. */
};

/**
 * @brief PID position controller.
 *
 * The math is identical to Motor::calculatePID and Motor::drive of the
 * first firmware:
 * @verbatim
   error   = (position - target) / 2
   control = Kp*error + Kd*edot + Ki*integral
   |control| <= BRAKE_LIMIT  -> brake
   control < 0 -> CW (position increases),  control > 0 -> CCW
   @endverbatim
 *
 * To try a different control algorithm, change or replace this class only;
 * wtfw::App and the HAL are not affected.
 */
class PositionController {
public:
	/** @brief Construct with the default gains from wt_fw_config.h and a cleared state. */
	PositionController();

	/** @brief Clear the integral, the previous error and the control output. */
	void reset();
	/** @brief Set new PID gains. @param g New gains. */
	void setGains(const Gains& g) { m_gains = g; }
	/** @brief Current PID gains. @return Reference to the gains. */
	const Gains& gains() const { return m_gains; }

	/**
	 * @brief Run one control step.
	 * @param[in]  positionPct  Measured position in percent.
	 * @param[in]  targetPct    Target position in percent.
	 * @param[out] drive        Drive decision, see #wt_drive_t.
	 * @param[out] pwmPercent   PWM duty cycle 0..100 (100 when braking).
	 */
	void update(float positionPct, float targetPct, uint8_t* drive, uint8_t* pwmPercent);

	/** @brief Control signal computed by the last update(). @return Raw control value. */
	float controlSignal() const { return m_control; }

private:
	Gains m_gains;				/**< Active PID gains. */
	float m_previousError;		/**< Error of the previous step (for the derivative term). */
	float m_errorIntegral;		/**< Accumulated error (integral term). */
	float m_control;			/**< Last control output. */
};

} /* namespace wtfw */

#endif /* WT_FW_POSITION_CONTROLLER_H_ */
