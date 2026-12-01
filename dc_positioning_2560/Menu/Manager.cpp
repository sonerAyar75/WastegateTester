/*
* Manager.cpp
*
* Created: 24.03.2024 18:00:24
*  Author: Soner Ayar
*/

#include "Manager.h"

Manager::Manager(){
	_pageBufferIndex = 0;
	_pageBuffer[_pageBufferIndex] = mainPage;
}

void Manager::start(Page* page){
	init_gpio();
	
	lcd.begin(20, 4);
	lcd.clear();
	
	infoScreen();
	
	init_timer5();
	sei();
	
	setCurrentPage(page);
}

void Manager::setCurrentPage(Page* page) {
	_currentPage = page;
	_currentPage->show();
}

void Manager::up() {
	_currentPage->up();
}

void Manager::down() {
	_currentPage->down();
}

void Manager::left() {
	_buttonState = _state_STOPPED;
	if(_pageBufferIndex>0) {
		_pageBufferIndex--;
		}else{
		//_pageBufferIndex = 0;
		_currentPage->_index = 0;
		_currentPage->_row = 1;
	}
	setCurrentPage(&_pageBuffer[_pageBufferIndex]);
}

void Manager::right() {
	_pageBuffer[_pageBufferIndex] = *_currentPage;
	if(_pageBufferIndex<PAGE_BUFFER_SIZE-1) {
		_pageBufferIndex++;
		}else{
		_pageBufferIndex = PAGE_BUFFER_SIZE-1;
	}
	
	uint8_t sreg;
	
	switch(_currentPage->_currentItem->_targetState){
		case _e_MAIN:
		setCurrentPage(&mainPage);
		break;
		
		case _e_WASTEGATE:
		wastegatePage._index = 0;
		wastegatePage._row = 1;
		setCurrentPage(&wastegatePage);
		break;
		
		case _e_SENSOR:
				sreg = SREG;
				cli();
				_buttonState=_state_STARTED;
				manualTestPage.initAdc();
				manualTestPage.initPID();
				manualTestPage.initTimer1();
				SREG = sreg;
				sei();
				lcd.clear();
				
				while(_buttonState == _state_STARTED){
					sensorTestPage.show();
				}
				
				manualTestPage.stop();
				setCurrentPage(&mainPage);
		break;
		
		case _e_AUTO_TEST:
				sreg = SREG;
				cli();
				_buttonState=_state_STARTED;
				manualTestPage.initAdc();
				manualTestPage.initPID();
				manualTestPage.initTimer1();
				SREG = sreg;
				sei();
				lcd.clear();
		
				while(_buttonState == _state_STARTED){
					autoTestPage.show();
				}
				
				autoTestPage.stop();
				setCurrentPage(&wastegatePage);
		break;
		
		case _e_MANUAL_TEST:
				sreg = SREG;
				cli();
				_buttonState=_state_STARTED;
				manualTestPage.initAdc();
				manualTestPage.initPID();
				manualTestPage.initTimer1();
				SREG = sreg;
				sei();
				lcd.clear();
				
				while(_buttonState == _state_STARTED){
					manualTestPage.show();
				}
				manualTestPage.stop();
				setCurrentPage(&wastegatePage);
		break;
	}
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
//*************************************
void Manager::init_timer5(){
	uint8_t sreg = SREG;
	cli();
	
	TIMSK5 = 0;
	TCCR5A = 0;
	TCCR5B = 0;
	
	TCCR5A |= (1<<WGM51);
	TCCR5B |= (1<<CS50) | (1<<CS52); //1/1024
	TIMSK5 |= (1<<OCIE5A);
	OCR5A = 249;
	
	SREG = sreg;
	sei();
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

Manager manager;

//*************************************
//BUTTON LISTENER - TIMER5 - OVERFLOW ISR
//*************************************
//	release mode
//*************************************
ISR(TIMER5_COMPA_vect){
	
	if(digitalRead(btnLEFT)==HIGH){
		manager._buttonState = _state_STOPPED;
		while(digitalRead(btnLEFT)==HIGH);
		manager.left();
	}
	
	if(manager._buttonState==_state_STOPPED){	
		if(digitalRead(btnUP)==HIGH){
			while(digitalRead(btnUP)==HIGH);
			manager.up();
		}
		
		if(digitalRead(btnDOWN)==HIGH){
			while(digitalRead(btnDOWN)==HIGH);
			manager.down();
		}
		
		if(digitalRead(btnRIGHT)==HIGH){
			while(digitalRead(btnRIGHT)==HIGH);
			manager.right();
		}
	}

}