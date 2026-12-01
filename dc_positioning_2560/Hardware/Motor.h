/*
 * Motor.h
 *
 * DC motor pozisyon kontrolu: Timer1 PWM, ADC geri besleme, PID, encoder.
 * Eskiden ManualTestPage icinde + Page.cpp'deki global degiskenlerdeydi;
 * uc test sayfasi da ayni nesneyi kullaniyor.
 */

#ifndef MOTOR_H_
#define MOTOR_H_

#include <stdint.h>

class Motor {
	public:
	Motor();

	// useEncoder = true  -> hedef encoder ile ayarlanir (manuel / sensor test)
	// useEncoder = false -> hedef yazilimdan verilir (otomatik test)
	void begin(bool useEncoder);
	void update();				// pozisyonu oku, PID hesapla, motoru sur
	void park();				// hedefi yavasca ENCODER_MIN'e indir
	void shutdown(bool brake);	// tum donanimi kapat (brake: EN HIGH = hizli fren)

	int  target();
	void setTarget(int t);
	float position() const { return _position; }
	float voltage() const { return _voltage; }

	// ISR'lerden cagrilir
	void onEncoderEdge();
	void onAdcSample(uint16_t value);

	private:
	void initTimer1();
	void initAdc();
	void resetPid();
	void readPosition();
	void calculatePID();
	void drive();

	volatile int _target;
	volatile uint16_t _adcAvg;
	uint16_t _adcSum;
	uint8_t _adcCount;
	uint8_t _lastClk;

	float _position;
	float _voltage;

	float _kp;
	float _ki;
	float _kd;
	float _previousError;
	float _errorIntegral;
	float _controlSignal;
};

extern Motor motor;

#endif /* MOTOR_H_ */
