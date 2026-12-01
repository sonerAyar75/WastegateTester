/*
 * MotorDriver.h - motor / sensor / encoder donanimi (sadece donanim).
 *
 *   - Timer1 PWM (20 kHz, OC1B) + L298N yon pinleri
 *   - ADC0 free-running, kesmede ortalama
 *   - Encoder INT1, adimlar kesmede biriktirilir
 *
 * PID ve test mantigi burada YOK; ortak katmanda (firmware-app).
 */

#ifndef MOTORDRIVER_H_
#define MOTORDRIVER_H_

#include <stdint.h>

class MotorDriver {
public:
	MotorDriver();

	void begin();

	// drive: wt_drive_t, pwmPercent: 0..100
	void setOutput(uint8_t drive, uint8_t pwmPercent);

	uint16_t positionAdc();		// ortalama ADC, atomik
	int8_t takeEncoderSteps();	// biriken adimlar, atomik al + sifirla

	// ISR'lerden
	void onAdcSample(uint16_t value);
	void onEncoderEdge();

private:
	void initTimer1();
	void initAdc();
	void initEncoder();

	volatile uint16_t _adcAvg;
	uint16_t _adcSum;
	uint8_t  _adcCount;

	volatile int8_t _encoderSteps;
	uint8_t _lastClk;
};

extern MotorDriver motorDriver;

#endif /* MOTORDRIVER_H_ */
