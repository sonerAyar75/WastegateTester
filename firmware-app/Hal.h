/*
 * Hal.h - donanim soyutlama katmani (Hardware Abstraction Layer).
 *
 * Uygulama (App) donanima sadece bu arayuz uzerinden erisir. Boylece ayni
 * uygulama kodu:
 *   - AVR'de      -> AvrHal     (firmware/Hardware/AvrHal.*)
 *   - PC'de       -> SimHal     (core: SimulatedDevice)
 *   - baska kartta-> yeni bir Hal gerceklestirmesi
 * ile calisir.
 *
 * C++98 uyumlu (Atmel Studio 7 / avr-gcc 5.4).
 */

#ifndef WT_FW_HAL_H_
#define WT_FW_HAL_H_

#include <stdint.h>

namespace wtfw {

class Hal {
public:

	/* Monoton artan zaman, ms */
	virtual uint32_t millis() = 0;

	/* Pozisyon sensorunun ortalamasi alinmis ADC degeri, 0..1023 */
	virtual uint16_t readPositionAdc() = 0;

	/* Motor cikisi.
	 * drive: wt_drive_t (COAST / CW / CCW / BRAKE)
	 * pwmPercent: 0..100 (COAST'ta yok sayilir) */
	virtual void setMotor(uint8_t drive, uint8_t pwmPercent) = 0;

	/* Son cagridan bu yana biriken encoder adimlari (+ / -). Atomik okunup sifirlanir. */
	virtual int8_t takeEncoderSteps() = 0;

	/* Seri porta yaz (bloklamadan veya kisa sure bloklayarak) */
	virtual void serialWrite(const uint8_t* data, uint8_t len) = 0;

protected:
	/* Sanal degil + protected: Hal isaretcisi uzerinden silinemez; boylece
	 * AVR'de operator delete gerekmez (dinamik bellek kullanilmiyor). */
	~Hal() {}
};

} /* namespace wtfw */

#endif /* WT_FW_HAL_H_ */
