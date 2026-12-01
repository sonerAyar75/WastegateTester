/*
 * PositionController.h - pozisyon PID'i ve surus karari.
 *
 * Matematik, ilk firmware'deki Motor::calculatePID + Motor::drive ile birebir aynidir:
 *   hata    = (pozisyon - hedef) / 2
 *   kontrol = Kp*hata + Kd*edot + Ki*integral
 *   |kontrol| <= BRAKE_LIMIT  -> fren
 *   kontrol < 0 -> CW (pozisyon artar),  kontrol > 0 -> CCW
 *
 * Baska bir kontrol algoritmasi denemek icin bu sinifi degistirmek / yenisini
 * yazmak yeterli; App ve HAL etkilenmez.
 */

#ifndef WT_FW_POSITION_CONTROLLER_H_
#define WT_FW_POSITION_CONTROLLER_H_

#include <stdint.h>

namespace wtfw {

struct Gains {
	float kp;
	float ki;
	float kd;
};

class PositionController {
public:
	PositionController();

	void reset();
	void setGains(const Gains& g) { m_gains = g; }
	const Gains& gains() const { return m_gains; }

	/* Bir kontrol adimi. Cikis: drive (wt_drive_t) ve pwmPercent. */
	void update(float positionPct, float targetPct, uint8_t* drive, uint8_t* pwmPercent);

	float controlSignal() const { return m_control; }

private:
	Gains m_gains;
	float m_previousError;
	float m_errorIntegral;
	float m_control;
};

} /* namespace wtfw */

#endif /* WT_FW_POSITION_CONTROLLER_H_ */
