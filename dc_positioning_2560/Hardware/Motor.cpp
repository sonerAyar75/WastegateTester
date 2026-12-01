/*
 * Motor.cpp
 */

#include "Board.h"
#include "Motor.h"
#include "adc.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
#include <math.h>

Motor motor;

Motor::Motor() {
	_target = ENCODER_MID;
	_adcAvg = 0;
	_adcSum = 0;
	_adcCount = 0;
	_lastClk = 1;
	_position = 0;
	_voltage = 0;
	resetPid();
}

void Motor::begin(bool useEncoder) {
	uint8_t sreg = SREG;
	cli();

	resetPid();
	_target = ENCODER_MID; //mid point
	initAdc();
	initTimer1();

	if(useEncoder){
		_lastClk = digitalRead(ENCODER_CLK);
		EICRA |= (1<<ISC10);	//INT1: any logical change
		EIFR = (1<<INTF1);		//clear stale flag
		EIMSK |= (1<<INT1);
	}else{
		EIMSK &= ~(1<<INT1);
	}

	SREG = sreg;
}

//*************************************
// Timer1 - Mode 9, phase & frequency correct PWM, TOP = OCR1A
// f = Fcpu / (2*ps*TOP) = 16 000 000 / (2*1*400) = 20 kHz
//*************************************
void Motor::initTimer1() {
	pinMode(motorEN, OUTPUT);

	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;

	TCCR1A |= (1<<WGM10);
	TCCR1B |= (1<<WGM13);
	TCCR1B |= (1<<CS10);		//prescaler 1
	TCCR1A |= (1<<COM1B1);		//OC1B non-inverting

	PWM_FREQ = PWM_TOP;
	PWM_DUTY = 0;
}

//*************************************
// ADC - free running, interrupt driven, ADC0, AVcc ref, /128
// ISR ortalama alip _adcAvg'a yaziyor; ana dongu bloklanmiyor.
//*************************************
void Motor::initAdc() {
	_adcSum = 0;
	_adcCount = 0;

	adc.core->enable = 0;
	adc.core->reference = __adc_reference__AREF_AS_AVcc;
	adc.core->channel = __adc_channel__ADC0;
	adc.core->prescale = __adc_prescale__DIV_128;
	adc.core->autoTriggerSource = __adc_autoTriggerSource__FREE_RUNNING_MODE;
	adc.core->autoTrigger = 1;
	adc.core->interrupt = 1;
	adc.core->enable = 1;
	adc.core->conversionStart = 1;
}

void Motor::resetPid() {
	_kp = 5;			//k_p
	_ki = 0.00036;		//k_i
	_kd = 0.00012;		//k_d
	_previousError = 0;
	_errorIntegral = 0;
	_controlSignal = 0;
}

int Motor::target() {
	int t;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
		t = _target;
	}
	return t;
}

void Motor::setTarget(int t) {
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
		_target = t;
	}
}

void Motor::readPosition() {
	uint16_t raw;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
		raw = _adcAvg;
	}

	_voltage = (float)raw / 1024.0 * 5.0;
	_position = (float)raw / 1024.0 * 100.0;

	if(_position >= 95) _position = 95;
	if(_position <= 5)  _position = 5;
}

void Motor::calculatePID() {
	const float deltaTime = DELTA_TIME;

	float errorValue = (_position - target()) / 2;

	float edot = (errorValue - _previousError) / deltaTime;
	_previousError = errorValue;

	_errorIntegral = _errorIntegral + (errorValue * deltaTime);

	_controlSignal = (_kp * errorValue) + (_kd * edot) + (_ki * _errorIntegral);
}

void Motor::drive() {
	int direction;
	if (_controlSignal < -PWM_BRAKE_LIMIT){
		direction = MOTOR_CW;
	}else if (_controlSignal > PWM_BRAKE_LIMIT){
		direction = MOTOR_CCW;
	}else{
		direction = MOTOR_STOP;
	}

	//PID cikisi yuzde olarak (0..100)
	int pwm = (int)fabs(_controlSignal);
	if (pwm > PWM_PERCENT_MAX) pwm = PWM_PERCENT_MAX;

	if (direction == MOTOR_CCW){
		digitalWrite(motorIN1,LOW);
		digitalWrite(motorIN3,LOW);
		digitalWrite(motorIN2,HIGH);
		digitalWrite(motorIN4,HIGH);
	}else if (direction == MOTOR_CW){
		digitalWrite(motorIN1,HIGH);
		digitalWrite(motorIN3,HIGH);
		digitalWrite(motorIN2,LOW);
		digitalWrite(motorIN4,LOW);
	}else{
		//brake
		digitalWrite(motorIN1,HIGH);
		digitalWrite(motorIN3,HIGH);
		digitalWrite(motorIN2,HIGH);
		digitalWrite(motorIN4,HIGH);
		pwm = PWM_PERCENT_MAX;
	}

	PWM_DUTY = PWM_PERCENT_TO_DUTY(pwm);
}

void Motor::update() {
	readPosition();
	calculatePID();
	drive();
}

void Motor::park() {
	EIMSK &= ~(1<<INT1);	//encoder artik hedefi degistirmesin
	int t = target();
	while(t > ENCODER_MIN){
		t--;
		setTarget(t);
		update();
		_delay_ms(5);
	}
}

void Motor::shutdown(bool brake) {
	adc.core->interrupt = 0;
	adc.core->autoTrigger = 0;
	adc.core->enable = 0;

	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;
	EIMSK &= ~(1<<INT1);

	digitalWrite(motorIN1,LOW);
	digitalWrite(motorIN3,LOW);
	digitalWrite(motorIN2,LOW);
	digitalWrite(motorIN4,LOW);
	digitalWrite(motorEN, brake ? HIGH : LOW);
}

//*************************************
// ISR callbacks
//*************************************
void Motor::onEncoderEdge() {
	uint8_t clk = digitalRead(ENCODER_CLK);
	if(clk != _lastClk){
		uint8_t dt = digitalRead(ENCODER_DT);
		int t = _target + ((dt == clk) ? -1 : 1);

		if(t < ENCODER_MIN) t = ENCODER_MIN;
		if(t > ENCODER_MAX) t = ENCODER_MAX;
		_target = t;
		_lastClk = clk;
	}
}

void Motor::onAdcSample(uint16_t value) {
	_adcSum += value;
	if(++_adcCount >= ADC_AVG_COUNT){
		_adcAvg = _adcSum >> ADC_AVG_SHIFT;
		_adcSum = 0;
		_adcCount = 0;
	}
}

ISR(ADC_vect){
	motor.onAdcSample(adc.readADC());
}

//Encoder ISR
ISR(INT1_vect){
	motor.onEncoderEdge();
}
