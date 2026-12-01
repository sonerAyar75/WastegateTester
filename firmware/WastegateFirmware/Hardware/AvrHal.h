/*
 * AvrHal.h - ortak uygulama katmaninin (wtfw::App) Arduino Mega 2560 baglantisi.
 *
 * Baska bir kart / surucu icin sadece bu sinifin bir benzeri yazilir;
 * App, PID ve protokol degismez.
 */

#ifndef AVRHAL_H_
#define AVRHAL_H_

#include "../../../firmware-app/Hal.h"

class AvrHal : public wtfw::Hal {
public:
	void begin();

	uint32_t millis();
	uint16_t readPositionAdc();
	void setMotor(uint8_t drive, uint8_t pwmPercent);
	int8_t takeEncoderSteps();
	void serialWrite(const uint8_t* data, uint8_t len);

	// Ana dongu: gelen seri baytlari App'e aktar
	int serialRead();	// -1: bayt yok
};

#endif /* AVRHAL_H_ */
