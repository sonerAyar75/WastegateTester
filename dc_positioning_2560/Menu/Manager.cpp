/*
* Manager.cpp
*
* Created: 24.03.2024 18:00:24
*  Author: Soner Ayar
*/

#include "Manager.h"
#ifndef F_CPU
#define F_CPU 16000000
#endif
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>

#define BIT_LEFT	(1<<0)
#define BIT_UP		(1<<1)
#define BIT_DOWN	(1<<2)
#define BIT_RIGHT	(1<<3)

Manager manager;

Manager::Manager(){
	_depth = 0;
	_activeTest = 0;
	_event = _btn_NONE;
	_lastButtons = 0;
}

void Manager::start(Page* root){
	init_gpio();

	lcd.begin(LCD_COLS, LCD_ROWS);
	lcd.clear();

	infoScreen();

	_depth = 0;
	push(root);
	current()->show();

	init_timer5();
	sei();

	//*************************************
	// MAIN LOOP
	// Tum is burada; ISR'ler sadece olay/olcum birakiyor.
	//*************************************
	for(;;){
		uint8_t ev = takeEvent();

		if(_activeTest){
			if(ev == _btn_LEFT){
				stopTest();
			}else{
				_activeTest->update();
			}
			continue;
		}

		switch(ev){
			case _btn_UP:		up();		break;
			case _btn_DOWN:		down();		break;
			case _btn_LEFT:		left();		break;
			case _btn_RIGHT:	right();	break;
			default: break;
		}
	}
}

uint8_t Manager::takeEvent(){
	uint8_t ev;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
		ev = _event;
		_event = _btn_NONE;
	}
	return ev;
}

void Manager::push(Page* page){
	if(_depth < PAGE_STACK_SIZE){
		_stack[_depth++] = page;
	}else{
		_stack[PAGE_STACK_SIZE - 1] = page;
	}
}

void Manager::up() {
	current()->up();
}

void Manager::down() {
	current()->down();
}

void Manager::left() {
	if(_depth > 1){
		_depth--;
	}else{
		current()->reset();
	}
	current()->show();
}

void Manager::right() {
	switch(current()->currentItem()._targetState){
		case _e_MAIN:
		_depth = 0;
		push(&mainPage);
		current()->show();
		break;

		case _e_WASTEGATE:
		wastegatePage.reset();
		push(&wastegatePage);
		current()->show();
		break;

		case _e_SENSOR:
		startTest(&sensorTestPage);
		break;

		case _e_AUTO_TEST:
		startTest(&autoTestPage);
		break;

		case _e_MANUAL_TEST:
		startTest(&manualTestPage);
		break;
	}
}

void Manager::startTest(TestPage* test){
	_activeTest = test;
	_activeTest->begin();
}

void Manager::stopTest(){
	_activeTest->end();
	_activeTest = 0;
	current()->show();
}

//*************************************
//GPIO initialization
//*************************************
void Manager::init_gpio() {

	pinMode(lcd_RS, OUTPUT);
	pinMode(lcd_EN, OUTPUT);
	pinMode(lcd_D4, OUTPUT);
	pinMode(lcd_D5, OUTPUT);
	pinMode(lcd_D6, OUTPUT);
	pinMode(lcd_D7, OUTPUT);

	pinMode(btnLEFT, INPUT);
	pinMode(btnUP, INPUT);
	pinMode(btnDOWN, INPUT);
	pinMode(btnRIGHT, INPUT);

	pinMode(ENCODER_CLK, INPUT);
	pinMode(ENCODER_DT, INPUT);

	pinMode(motorIN1, OUTPUT);
	pinMode(motorIN2, OUTPUT);
	pinMode(motorIN3, OUTPUT);
	pinMode(motorIN4, OUTPUT);

}

//*************************************
//BUTTON LISTENER - TIMER5
// CTC mode 4 (WGM52), 1/1024, OCR5A=249 -> 16 MHz/1024/250 = 62.5 Hz (16 ms)
//*************************************
void Manager::init_timer5(){
	uint8_t sreg = SREG;
	cli();

	TIMSK5 = 0;
	TCCR5A = 0;
	TCCR5B = 0;
	TCNT5 = 0;
	OCR5A = 249;

	TCCR5B |= (1<<WGM52);
	TCCR5B |= (1<<CS50) | (1<<CS52); //1/1024
	TIMSK5 |= (1<<OCIE5A);

	SREG = sreg;
}

//*************************************
//INFO SCREEN
//*************************************
void Manager::infoScreen(){
	lcd.clear();
	lcd.setCursor(0, 0); lcd.print(" WASTEGATE & SENSOR ");
	lcd.setCursor(0, 1); lcd.print("    TEST CiHAZi     ");
	lcd.setCursor(0, 2); lcd.print("   ver: 1.56.2403   ");
	lcd.setCursor(0, 3); lcd.print("[                  ]");

	_delay_ms(50);

	for (uint8_t i = 1; i < 19; i++) {
		lcd.setCursor(i, 3);
		lcd.write(0xFF);
		_delay_ms(5);
	}

	_delay_ms(500);
	lcd.clear();
}

//*************************************
// Buton okuma - release mode
// 16 ms ornekleme ayni zamanda debounce gorevi goruyor.
// Birakilan butonu olay olarak birakir, bekleme / LCD / menu islemi yapmaz.
//*************************************
void Manager::onTimerTick(){
	uint8_t now = 0;
	if(digitalRead(btnLEFT)  == HIGH) now |= BIT_LEFT;
	if(digitalRead(btnUP)    == HIGH) now |= BIT_UP;
	if(digitalRead(btnDOWN)  == HIGH) now |= BIT_DOWN;
	if(digitalRead(btnRIGHT) == HIGH) now |= BIT_RIGHT;

	uint8_t released = _lastButtons & (uint8_t)~now;
	_lastButtons = now;

	//LEFT her zaman oncelikli (test durdurma)
	if(released & BIT_LEFT)			_event = _btn_LEFT;
	else if(released & BIT_UP)		_event = _btn_UP;
	else if(released & BIT_DOWN)	_event = _btn_DOWN;
	else if(released & BIT_RIGHT)	_event = _btn_RIGHT;
}

ISR(TIMER5_COMPA_vect){
	manager.onTimerTick();
}
