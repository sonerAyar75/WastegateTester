/*
* Page.cpp
*
* Created: 24.03.2024 18:00:09
*  Author: Soner Ayar
*/

//L298N
//IN1-

#include "../include/Arduino.h"
#include "Page.h"

LiquidCrystal lcd(lcd_RS, lcd_EN, lcd_D4, lcd_D5, lcd_D6, lcd_D7);

int PWMValue;
int motorDirection;
volatile int potPinValue;
float targetPosition;

volatile float motorPosition;
float previousMotorPosition;

volatile int rotaryPosition;

//PID
float proportional;
float integral;
float derivative;
float controlSignal;

//PID - Without time calculation
//as deltaTime is constant
float previousError;
float errorIntegral;
float deltaTime;
float errorValue;
float edot;

Page::Page() {}

Page::Page(e_state_t state){
	_state = state;
}

Page::Page(Item* items, uint8_t size, e_state_t state){
	_items = items;
	_size = size;
	_state = state;
	_index = 0;
	_row = 1;
	_currentItem = &items[_index];
}

void Page::up(){
	if(_index!=0){
		_index--;
		_row--;
		
		if(_row<1) _row = 4;
	}
	
	show();
}
void Page::down(){
	if(_index!= _size-4){
		_index++;
		_row++;
		if(_row>4)_row = 1;
	}

	show();
}
void Page::show(){
	_currentItem = &_items[_index];
	//_state = _currentItem->_targetState;
	
	lcd.clear();
	
	switch(_row) {
		case 1:
		lcd.setCursor(0,0); lcd.print(">"); lcd.setCursor(1,0); lcd.print(_items[_index]._displayName);
		lcd.setCursor(0,1); lcd.print(" "); lcd.setCursor(1,1); lcd.print(_items[_index+1]._displayName);
		lcd.setCursor(0,2); lcd.print(" "); lcd.setCursor(1,2); lcd.print(_items[_index+2]._displayName);
		lcd.setCursor(0,3); lcd.print(" "); lcd.setCursor(1,3); lcd.print(_items[_index+3]._displayName);
		break;
		
		case 2:
		lcd.setCursor(0,0); lcd.print(" "); lcd.setCursor(1,0); lcd.print(_items[_index-1]._displayName);
		lcd.setCursor(0,1); lcd.print(">"); lcd.setCursor(1,1); lcd.print(_items[_index]._displayName);
		lcd.setCursor(0,2); lcd.print(" "); lcd.setCursor(1,2); lcd.print(_items[_index+1]._displayName);
		lcd.setCursor(0,3); lcd.print(" "); lcd.setCursor(1,3); lcd.print(_items[_index+2]._displayName);
		break;
		
		case 3:
		lcd.setCursor(0,0); lcd.print(" "); lcd.setCursor(1,0); lcd.print(_items[_index-2]._displayName);
		lcd.setCursor(0,1); lcd.print(" "); lcd.setCursor(1,1); lcd.print(_items[_index-1]._displayName);
		lcd.setCursor(0,2); lcd.print(">"); lcd.setCursor(1,2); lcd.print(_items[_index]._displayName);
		lcd.setCursor(0,3); lcd.print(" "); lcd.setCursor(1,3); lcd.print(_items[_index+1]._displayName);
		break;
		
		case 4:
		lcd.setCursor(0,0); lcd.print(" "); lcd.setCursor(1,0); lcd.print(_items[_index-3]._displayName);
		lcd.setCursor(0,1); lcd.print(" "); lcd.setCursor(1,1); lcd.print(_items[_index-2]._displayName);
		lcd.setCursor(0,2); lcd.print(" "); lcd.setCursor(1,2); lcd.print(_items[_index-1]._displayName);
		lcd.setCursor(0,3); lcd.print(">"); lcd.setCursor(1,3); lcd.print(_items[_index]._displayName);
		break;

	}
}

void ManualTestPage::initTimer1(){
	pinMode(motorEN, OUTPUT);
	
	//Reset Timer1
	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;
	
	//Set Timer1
	// Mode 9 - PWM, phase and frequency correct on OCR1A
	TCCR1A |= (1<<WGM10);
	TCCR1B |= (1<<WGM13);
	
	//top = Fcpu / ( 2*ps*freq )
	//top = 16 000 000 / ( 2*1*80 000 )
	//top = 100
	
	// Prescaler
	TCCR1B |= (1<<CS10);				//1
	//TCCR1B |= (1<<CS11);				//8
	//TCCR1B |= (1<<CS10) | (1<<CS11);	//64
	//TCCR1B |= (1<<CS12);				//256
	//TCCR1B |= (1<<CS10) | (1<<CS11);	//1024
	
	//OC1A - OC1B behavior
	TCCR1A |= (1<<COM1B1);
	
	// Frequency
	PWM_FREQ = PWM_FREQ_MANUAL_VALUE;
	
	// Duty
	PWM_DUTY = 0;
}

void ManualTestPage::initAdc(){
	adc.core->enable = 1;
	adc.core->reference = __adc_reference__AREF_AS_AVcc;
	adc.core->channel = __adc_channel__ADC0;
	adc.core->prescale = __adc_prescale__DIV_128;
	adc.core->interrupt = 1;
	adc.core->conversionStart = 1;
}

volatile void ManualTestPage::interruptHandler(){
	static bool last_clk = 1;
	volatile bool clk = digitalRead(ENCODER_CLK);
	if(clk != last_clk){
		volatile bool dt = digitalRead(ENCODER_DT);
		rotaryPosition += (dt == clk) ? -1 : 1 ;
		
		if(rotaryPosition<ENCODER_MIN) rotaryPosition = ENCODER_MIN;
		if(rotaryPosition>ENCODER_MAX) rotaryPosition = ENCODER_MAX;
		last_clk = clk;
	}
}
long m_ap(long a, long min, long max, long newMin, long newMax){

	return newMin + a * (newMax- newMin) / max-min;
}

//0-100 -> 20-40
//50 -> 20 + 50 * 20 / 100
// 20 + 10 -> 30

void ManualTestPage::calculatePID(){

	for(int i=1; i<=128; i++){
		motorPosition += adc.readADC();
	}

	motorPosition = motorPosition/128;

	motorPosition = ((float)motorPosition/1024*100);
	if(motorPosition >= 95) {
		motorPosition = 95;
	}
	
	if(motorPosition <= 5) {
		motorPosition = 5;
	}
	
	
// 	lcd.setCursor(0,0);
// 	lcd.print(rotaryPosition);
// 	
// 	lcd.setCursor(0,1);
// 	lcd.print((int)motorPosition);
	
	
	deltaTime = DELTA_TIME;

	errorValue = (motorPosition - rotaryPosition)/2; //**************
	
	edot = (errorValue - previousError) / deltaTime;
	previousError = errorValue;
	
	errorIntegral = errorIntegral + (errorValue * deltaTime);
	
	controlSignal = (proportional * errorValue) + (derivative * edot) + (integral * errorIntegral);

}

void ManualTestPage::driveMotor(){

	if (controlSignal < -PWM_BRAKE_LIMIT){
		motorDirection = MOTOR_CW;
		}else if (controlSignal > PWM_BRAKE_LIMIT){
		motorDirection = MOTOR_CCW;
		}else{
		motorDirection = MOTOR_STOP;
	}
	
	//---------------------------------------------------------------------------
	//Speed
	PWMValue = (int)fabs(controlSignal);
	//PWMValue = rotaryPosition; //for testing
	if (PWMValue > 100){
		PWMValue = 100;
	}

	if (motorDirection == MOTOR_CCW){
		
		digitalWrite(motorIN1,LOW);
		digitalWrite(motorIN3,LOW);
		digitalWrite(motorIN2,HIGH);
		digitalWrite(motorIN4,HIGH);
		}else if (motorDirection == MOTOR_CW){
		digitalWrite(motorIN1,HIGH);
		digitalWrite(motorIN3,HIGH);
		digitalWrite(motorIN2,LOW);
		digitalWrite(motorIN4,LOW);
		}else{
		digitalWrite(motorIN1,HIGH);
		digitalWrite(motorIN3,HIGH);
		digitalWrite(motorIN2,HIGH);
		digitalWrite(motorIN4,HIGH);
		PWMValue = 100;
	}

	PWM_DUTY = PWMValue;
	//PWM_DUTY = rotaryPosition;
	
}

//@overload
void ManualTestPage::show(){
	
	lcd.setCursor(0,0);
	lcd.print(rotaryPosition);
	lcd.setCursor(0,1);
	lcd.print((int)motorPosition);
	
	calculatePID();
	driveMotor();
	
}

void ManualTestPage::initPID(){
	PWMValue = 0;
	motorDirection = MOTOR_STOP;
	potPinValue = 0;
	targetPosition = 0;

	motorPosition = 0;
	previousMotorPosition = 0;

	//PID
	proportional = 5; //k_p = 2.5
	integral = 0.00036; //k_i = 0.0036
	derivative = 0.00012; //k_d = 0.0012
	controlSignal = 0; //u -  (PV)

	//PID - Without time calculation
	//as deltaTime is constant
	previousError = 0;
	errorIntegral = 0;
	deltaTime = 0;
	errorValue = 0;
	edot = 0;
	
	//encoder
	EICRA |= (1<<ISC10);
	EIMSK |= (1<<INT1);
	//rotaryPosition = ENCODER_MIN;
	rotaryPosition = ENCODER_MIN + ((ENCODER_MAX-ENCODER_MIN)/2); //mid point
}

void ManualTestPage::stop() {
	
	//lcd.clear();
	
	while(rotaryPosition>ENCODER_MIN){
		rotaryPosition--;
		calculatePID();
		driveMotor();
		_delay_ms(5);
	}
	
	adc.core->enable = 0;
	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;
	EIMSK &= ~(1<<INT1);
	digitalWrite(motorIN1,LOW);
	digitalWrite(motorIN3,LOW);
	digitalWrite(motorIN2,LOW);
	digitalWrite(motorIN4,LOW);
	digitalWrite(motorEN, LOW);
}

//@overload
void AutoTestPage::show() {
	
	int i;
	for(i = ENCODER_MIN; i<ENCODER_MAX; i++){
		lcd.setCursor(0,0);
		lcd.print(rotaryPosition);
		
		lcd.setCursor(0,1);
		lcd.print((int)motorPosition);
		
		_delay_us(100);
		
		rotaryPosition = i;
		manualTestPage.calculatePID();
		manualTestPage.driveMotor();
	}
	
	for(i = ENCODER_MAX; i>ENCODER_MIN; i--){
		lcd.setCursor(0,0);
		lcd.print(rotaryPosition);
		
		lcd.setCursor(0,1);
		lcd.print((int)motorPosition);
		
		_delay_us(100);
		
		rotaryPosition = i;
		manualTestPage.calculatePID();
		manualTestPage.driveMotor();
	}
	
}

void AutoTestPage::stop() {
	
	lcd.clear();
	
// 	rotaryPosition = ENCODER_MIN + ((ENCODER_MAX-ENCODER_MIN)/2); //mid point
// 	manualTestPage.calculatePID();
// 	manualTestPage.driveMotor();
// 	
// 	while(rotaryPosition>ENCODER_MIN){
// 		rotaryPosition--;
// 		manualTestPage.calculatePID();
// 		manualTestPage.driveMotor();
// 		_delay_ms(5);
// 	}
	
	
	
	adc.core->enable = 0;
	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;
	EIMSK &= ~(1<<INT1);
	digitalWrite(motorIN1,LOW);
	digitalWrite(motorIN3,LOW);
	digitalWrite(motorIN2,LOW);
	digitalWrite(motorIN4,LOW);
	digitalWrite(motorEN, HIGH);
}

void SensorTestPage::stop() {
	
	lcd.clear();
	adc.core->enable = 0;
	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;
	EIMSK &= ~(1<<INT1);
	digitalWrite(motorIN1,LOW);
	digitalWrite(motorIN3,LOW);
	digitalWrite(motorIN2,LOW);
	digitalWrite(motorIN4,LOW);
	digitalWrite(motorEN, LOW);
}
float volt;
void SensorTestPage::calculatePID(){

	for(int i=1; i<=128; i++){
		motorPosition += adc.readADC();
	}

	motorPosition = motorPosition / 128;
	volt = (float)(motorPosition / 1024.0 * 5.0 );
	motorPosition = (float)(motorPosition / 1024 * 100 );
	
	if(motorPosition >= 95) {
		motorPosition = 95;
	}
	
	if(motorPosition <= 5) {
		motorPosition = 5;
	}

	lcd.setCursor(0,0);
	lcd.print(rotaryPosition);
	
	lcd.setCursor(0,1);
	lcd.print(volt);
	
	
	deltaTime = DELTA_TIME;

	errorValue = (motorPosition - rotaryPosition)/2; //**************
	
	edot = (errorValue - previousError) / deltaTime;
	previousError = errorValue;
	
	errorIntegral = errorIntegral + (errorValue * deltaTime);
	
	controlSignal = (proportional * errorValue) + (derivative * edot) + (integral * errorIntegral);

}

//@overload
void SensorTestPage::show() {
	calculatePID();
	manualTestPage.driveMotor();
}

ISR(ADC_vect){
	adc.core->conversionStart = 1;
}

//Encoder ISR
ISR(INT1_vect){
	manualTestPage.interruptHandler();
}

Page mainPage(mainPageItems, mainPageSize, _e_MAIN);
Page wastegatePage(wastegatePageItems, wastegatePageSize, _e_WASTEGATE);
AutoTestPage autoTestPage;
ManualTestPage manualTestPage;
SensorTestPage sensorTestPage;


