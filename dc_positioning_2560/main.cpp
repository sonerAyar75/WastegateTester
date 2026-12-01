
#define F_CPU	16000000UL
#include "Arduino.h"
#include <util/delay.h>
#include <avr/io.h>
#include <stdio.h>
#include <stdlib.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <math.h>

#include "LiquidCrystal.h"
#include "gpio_2560.h"
#include "io_data.h"
#include "adc.h"

#include "io_data.h"

LiquidCrystal lcd(6, 5, 7, 8, 9, 10);

#define ENCODER_MIN		20
#define ENCODER_MAX		95

//Frequency
#define PWM_FREQ				OCR1A
#define PWM_FREQ_AUTO_VALUE		102
#define PWM_FREQ_MANUAL_VALUE	51

//PWM Duty
#define PWM_DUTY				OCR1B

//Motor
#define MOTOR_CW    			1
#define MOTOR_CCW   			-1
#define MOTOR_STOP 				0

//P.I.D
#define DELTA_TIME				10

#define motorIN1	A9
#define motorIN2	A10
#define motorEN		12
#define motorPOT	A0


uint8_t s= 0;
volatile int prev_per=0;
volatile int start_time=0;
volatile int prev_pwm=0;
volatile int prev_duty=0;
volatile int stop_time=0;
volatile uint16_t duty;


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

volatile int on;
volatile int off;
volatile uint8_t state;
char buff[10];

void calculatePID(){

	for(int i=1; i<=512; i++){
		motorPosition += adc.readADC();
	}

	motorPosition = motorPosition/512;

	//motorPosition = adc.readADC();
	
	motorPosition = (float)(motorPosition/1024*100);
	if(motorPosition >= 95) motorPosition = 95;
	if(motorPosition <= 5) motorPosition = 5;

	sprintf(buff, "%d   ", (int)rotaryPosition);
	lcd.setCursor(0,0);
	lcd.print(buff);
	
	sprintf(buff, "%d   ", (int)motorPosition);
	lcd.setCursor(0,1);
	lcd.print(buff);
	
	deltaTime = DELTA_TIME;

	errorValue = (motorPosition - rotaryPosition);
	edot = (errorValue - previousError) / deltaTime;
	previousError = errorValue;
	
	errorIntegral = errorIntegral + (errorValue * deltaTime);
	
	controlSignal = (proportional * errorValue) + (derivative * edot) + (integral * errorIntegral);

}


void driveMotor(){

	if (controlSignal < 0){
		motorDirection = MOTOR_CW;
		}else if (controlSignal > 0){
		motorDirection = MOTOR_CCW;
		}else{
		motorDirection = MOTOR_STOP;
	}
	
	//---------------------------------------------------------------------------
	//Speed
	PWMValue = (int)fabs(controlSignal);
	if (PWMValue > 255){
		PWMValue = 255; //Limit - 255
	}

	if (motorDirection == MOTOR_CCW){
		
		digitalWrite(motorIN1,LOW);
		digitalWrite(motorIN2,HIGH);
		}else if (motorDirection == MOTOR_CW){
		digitalWrite(motorIN1,HIGH);
		digitalWrite(motorIN2,LOW);
		}else{
		digitalWrite(motorIN1,HIGH);
		digitalWrite(motorIN2,HIGH);
		PWMValue = 255;
	}

	PWM_DUTY = PWMValue;
	
}


void init_timer1(){
	
	pinMode(motorEN, OUTPUT);
	
	//Reset Timer1
	TIMSK1 = 0;
	TCCR1A = 0;
	TCCR1B = 0;
	
	//Set Timer1
	// Mode 9 - PWM, phase and frequency correct on OCR1A
	TCCR1A |= (1<<WGM10);
	TCCR1B |= (1<<WGM13);
	
	// Prescaler
	//TCCR1B |= (1<<CS10);				//1
	//TCCR1B |= (1<<CS11);				//8
	//TCCR1B |= (1<<CS10) | (1<<CS11);	//64
	TCCR1B |= (1<<CS12);				//256
	//TCCR1B |= (1<<CS10) | (1<<CS11);	//1024
	
	
	
	
	//OC1A - OC1B behavior
	TCCR1A |= (1<<COM1B1);
	
	// Frequency
	PWM_FREQ = PWM_FREQ_MANUAL_VALUE;
	
	// Duty
	PWM_DUTY = 0;
	
}

void init_timer5(){
	TIMSK5 = 0;
	TCCR5A = 0;
	TCCR5B = 0;
	
	TCCR5B |= (1<<CS51); //1/8
	
	TCCR5A |= (1<<WGM50) | (1<<WGM51);
	TCCR5B |= (1<<WGM52) | (1<<WGM53);
	
	TCCR5B |= (1<<ICES5);
	TIMSK5 |= (1<<ICIE5);
	
	OCR5A = 1000;
	
}


volatile void interruptHandler(){
	static bool last_clk = 1;
	bool clk = ENCODER_PIN_REG->ENCODER_CLK;
	if(clk != last_clk){
		bool dt = ENCODER_PIN_REG->ENCODER_DT;
		rotaryPosition += (dt == clk) ? 1 : -1 ;
		
		if(rotaryPosition<ENCODER_MIN) rotaryPosition = ENCODER_MIN;
		if(rotaryPosition>ENCODER_MAX) rotaryPosition = ENCODER_MAX;
		last_clk = clk;
	}
}


//Encoder ISR
ISR(INT1_vect){
	interruptHandler();
}


ISR(TIMER5_CAPT_vect){
	if(s==0){
		start_time = ICR5;
		TCCR5B &= ~(1<<ICES5);
		s = 1;
	}
	
	if(s == 1){
		stop_time = ICR5;
		TCCR5B |= (1<<ICES5);
		s = 0;
	}
	

	duty = (stop_time - start_time);


	//sprintf(buff, "%d    %d    %d    ", start_time, stop_time, duty);
	//lcd.setCursor(0,0);
	//lcd.print(buff);
	
}



int main(){
	
	lcd.begin(20, 4);
	
	pinMode(motorIN1, OUTPUT);
	pinMode(motorIN2, OUTPUT);
	pinMode(motorEN, OUTPUT);
	pinMode(motorPOT, INPUT);
	
	PWMValue = 0;
	motorDirection = MOTOR_STOP;
	potPinValue = 0;
	targetPosition = 0;

	motorPosition = 0;
	previousMotorPosition = 0;


	//PID
	proportional = 1.0; //k_p = 2.5
	integral = 0.00015; //k_i = 0.0036
	derivative = 0.01; //k_d = 0.0012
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
	rotaryPosition = ENCODER_MIN + ((ENCODER_MAX-ENCODER_MIN)/2); //mid point
	state = 0;
	
	adc.core->enable = 1;
	adc.core->reference = __adc_reference__AREF_AS_AVcc;
	adc.core->channel = __adc_channel__ADC0;
	adc.core->prescale = __adc_prescale__DIV_128;
	adc.core->interrupt = 1;
	adc.core->conversionStart = 1;

	init_timer1();
	init_timer5();
	sei();

	
	while(1){
		
		
		calculatePID();
		driveMotor();
		

		
	}
	
}

ISR(ADC_vect){
	//lcd.home();
	//lcd.print(adc.dataReg->value);
	adc.core->conversionStart = 1;
}









