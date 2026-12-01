// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Manager.cpp
 * @brief   Implementation of the Manager main loop and menu navigation.
 * @ingroup firmware_menu
 *
 * @author    Soner Ayar
 * @date      Created 24.03.2024
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "Manager.h"
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>

/** @name Button bitmap bits
 * @{ */
#define BIT_LEFT	(1<<0)		///< Left button.
#define BIT_UP		(1<<1)		///< Up button.
#define BIT_DOWN	(1<<2)		///< Down button.
#define BIT_RIGHT	(1<<3)		///< Right button.
/** @} */

Manager::Manager(AvrHal& hal, wtfw::App& app)
	: _hal(hal)
	, _app(app)
{
	_depth = 0;
	_activeView = 0;
	_lastRefresh = 0;
	_event = _btn_NONE;
	_lastButtons = 0;
}

void Manager::start(Page* root){
	init_buttons();
	lcd.begin();

	infoScreen();

	_hal.begin();		// SysTick, motor/ADC/encoder, serial port
	init_timer5();
	sei();
	_app.begin();

	_depth = 0;
	push(root);
	current()->show();

	//*************************************
	// MAIN LOOP
	// ISRs only leave events / measurements behind; all work is done here.
	//*************************************
	for(;;){
		int b;
		while((b = _hal.serialRead()) >= 0){
			_app.onSerialByte((uint8_t)b);
		}

		_app.poll();

		uint8_t ev = takeEvent();
		if(ev != _btn_NONE) handleEvent(ev);

		syncWithApp();

		if(_activeView && (uint32_t)(_hal.millis() - _lastRefresh) >= LCD_REFRESH_MS){
			_lastRefresh = _hal.millis();
			_activeView->show(_app);
		}
	}
}

//*************************************
// App state <-> screen
// The screen follows the test no matter where (LCD / PC) it was started.
//*************************************
TestPage* Manager::viewForMode(uint8_t mode){
	switch(mode){
		case WT_MODE_AUTO:   return &autoTestPage;
		case WT_MODE_SENSOR: return &sensorTestPage;
		default:             return &manualTestPage;
	}
}

void Manager::syncWithApp(){
	const bool running = _app.state() != WT_STATE_IDLE;

	if(running && !_activeView){
		_activeView = viewForMode(_app.mode());
		lcd.clear();
		_lastRefresh = _hal.millis() - LCD_REFRESH_MS;	//draw immediately
	}else if(!running && _activeView){
		_activeView = 0;
		current()->show();
	}
}

void Manager::handleEvent(uint8_t ev){
	if(_activeView){
		if(ev == _btn_LEFT) _app.stopTest();	//manual/sensor: parks, automatic: stops at once
		return;
	}

	switch(ev){
		case _btn_UP:		up();		break;
		case _btn_DOWN:		down();		break;
		case _btn_LEFT:		left();		break;
		case _btn_RIGHT:	right();	break;
		default: break;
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
		_app.startTest(WT_MODE_SENSOR);
		break;

		case _e_AUTO_TEST:
		_app.startTest(WT_MODE_AUTO);
		break;

		case _e_MANUAL_TEST:
		_app.startTest(WT_MODE_MANUAL);
		break;
	}
}

//*************************************
//Buttons are inputs (external pull-down, internal pull-up off). LCD pins are set in Lcd::begin.
//*************************************
void Manager::init_buttons() {
	BIT_CLR(BTN_LEFT_DDR,  BTN_LEFT_BIT);
	BIT_CLR(BTN_UP_DDR,    BTN_UP_BIT);
	BIT_CLR(BTN_DOWN_DDR,  BTN_DOWN_BIT);
	BIT_CLR(BTN_RIGHT_DDR, BTN_RIGHT_BIT);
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
	lcd.setCursor(0, 1); lcd.print("       TESTER       ");
	lcd.setCursor(0, 2); lcd.print(" ver: 2.0 (serial)  ");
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
// Button sampling - release mode
// Sampling every 16 ms also debounces the buttons.
//*************************************
void Manager::onTimerTick(){
	uint8_t now = 0;
	if(BIT_GET(BTN_LEFT_PIN,  BTN_LEFT_BIT))  now |= BIT_LEFT;
	if(BIT_GET(BTN_UP_PIN,    BTN_UP_BIT))    now |= BIT_UP;
	if(BIT_GET(BTN_DOWN_PIN,  BTN_DOWN_BIT))  now |= BIT_DOWN;
	if(BIT_GET(BTN_RIGHT_PIN, BTN_RIGHT_BIT)) now |= BIT_RIGHT;

	uint8_t released = _lastButtons & (uint8_t)~now;
	_lastButtons = now;

	//LEFT always has priority (stops the test)
	if(released & BIT_LEFT)			_event = _btn_LEFT;
	else if(released & BIT_UP)		_event = _btn_UP;
	else if(released & BIT_DOWN)	_event = _btn_DOWN;
	else if(released & BIT_RIGHT)	_event = _btn_RIGHT;
}

/** @brief Timer5 compare-match A interrupt (62.5 Hz): samples the buttons. */
ISR(TIMER5_COMPA_vect){
	manager.onTimerTick();
}
