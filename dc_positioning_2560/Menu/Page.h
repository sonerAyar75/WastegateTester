/*
* Page.h
*
* Created: 24.03.2024 17:59:22
*  Author: Soner Ayar
*/


#ifndef PAGE_H_
#define PAGE_H_

#define F_CPU	16000000UL

#include <util/delay.h>
#include <avr/io.h>
#include <stdio.h>
#include <stdlib.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <math.h>
#include "Item.h"
#include "../Hardware/LiquidCrystal.h"
#include "../include/Arduino.h"
#include "../Hardware/adc.h"

#define btnLEFT		14
#define btnUP		15
#define btnDOWN		16
#define btnRIGHT	17

#define motorIN1	A9
#define motorIN2	A10
#define motorIN3	A11
#define motorIN4	A12
#define motorEN		12 //PWM
#define motorPOT	A0

//driveMotor() -> limiting the min PWM
#define PWM_BRAKE_LIMIT	25

#define ENCODER_CLK		20
#define ENCODER_DT		19

#define ENCODER_MIN		20
#define ENCODER_MAX		95

//Frequency
#define PWM_FREQ				OCR1A
#define PWM_FREQ_AUTO_VALUE		100
#define PWM_FREQ_MANUAL_VALUE	100

//PWM Duty
#define PWM_DUTY				OCR1B

//Motor
#define MOTOR_CW		1
#define MOTOR_CCW		-1
#define MOTOR_STOP		0

//P.I.D
#define DELTA_TIME		10

#define _state_STOPPED	0
#define _state_STARTED	1

#define lcd_RS	6
#define lcd_EN	5
#define lcd_D4	7
#define lcd_D5	8
#define lcd_D6	9
#define lcd_D7	10

extern LiquidCrystal lcd;

class Page{
	public:
	uint8_t _size;
	uint8_t _index;
	uint8_t _row;
	Item* _items;
	Item* _currentItem;
	e_state_t _state;
	
	Page();
	Page(e_state_t state);
	Page(Item* items, uint8_t size, e_state_t state);
	void up();
	void down();
	virtual void show();

};

class ManualTestPage : public Page{
	public:
	void initTimer1();
	void initAdc();
	void initPID();
	void driveMotor();
	void calculatePID();
	void stop();
	
	public:
	//@overload
	void show();
	volatile void interruptHandler();

};

class AutoTestPage : public Page{
	public:
// 	void initTimer1();
// 	void initAdc();
// 	void initPID();
// 	void driveMotor();
// 	void calculatePID();
 	void stop();
	
	public:
	//@overload
	void show();
	volatile void interruptHandler();
	
};

class SensorTestPage : public Page{
	public:

	void initAdc();
	void calculatePID();
	void stop();
	
	//@overload
	void show();

};

extern Page mainPage;
extern Page wastegatePage;
extern ManualTestPage manualTestPage;
extern AutoTestPage autoTestPage;
extern SensorTestPage sensorTestPage;

#endif /* PAGE_H_ */