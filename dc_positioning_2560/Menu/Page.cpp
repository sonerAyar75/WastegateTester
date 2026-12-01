/*
* Page.cpp
*
* Created: 24.03.2024 18:00:09
*  Author: Soner Ayar
*/

#include "Page.h"
#include "../Hardware/Motor.h"
#include <util/delay.h>

LiquidCrystal lcd(lcd_RS, lcd_EN, lcd_D4, lcd_D5, lcd_D6, lcd_D7);

//*************************************
// Page
//*************************************
Page::Page(const Item* items, uint8_t size){
	_items = items;
	_size = size;
	_index = 0;
	_top = 0;
}

void Page::reset(){
	_index = 0;
	_top = 0;
}

void Page::up(){
	if(_index > 0){
		_index--;
		if(_index < _top) _top = _index;
	}
	show();
}

void Page::down(){
	if(_index + 1 < _size){
		_index++;
		if(_index >= _top + LCD_ROWS) _top = _index - LCD_ROWS + 1;
	}
	show();
}

void Page::show(){
	lcd.clear();
	for(uint8_t row = 0; row < LCD_ROWS && (_top + row) < _size; row++){
		uint8_t i = _top + row;
		lcd.setCursor(0, row);
		lcd.print(i == _index ? '>' : ' ');
		lcd.print(_items[i]._displayName);
	}
}

//*************************************
// Helpers
//*************************************
static void printAt(uint8_t col, uint8_t row, int value){
	lcd.setCursor(col, row);
	lcd.print(value);
	lcd.print("   ");	//onceki uzun sayinin artiklarini sil
}

static void printAt(uint8_t col, uint8_t row, float value){
	lcd.setCursor(col, row);
	lcd.print(value);
	lcd.print("   ");
}

//*************************************
// Manual test - hedef encoder ile
//*************************************
void ManualTestPage::begin(){
	lcd.clear();
	motor.begin(true);
}

void ManualTestPage::update(){
	printAt(0, 0, motor.target());
	printAt(0, 1, (int)motor.position());
	motor.update();
}

void ManualTestPage::end(){
	motor.park();
	motor.shutdown(false);
}

//*************************************
// Auto test - hedef MIN <-> MAX arasinda gidip gelir (bloklamadan, her update'te bir adim)
//*************************************
AutoTestPage::AutoTestPage(){
	_position = ENCODER_MIN;
	_direction = 1;
}

void AutoTestPage::begin(){
	lcd.clear();
	motor.begin(false);
	_position = ENCODER_MIN;
	_direction = 1;
}

void AutoTestPage::update(){
	printAt(0, 0, motor.target());
	printAt(0, 1, (int)motor.position());

	_delay_us(100);

	motor.setTarget(_position);
	motor.update();

	_position += _direction;
	if(_position >= ENCODER_MAX) _direction = -1;
	if(_position <= ENCODER_MIN) _direction = 1;
}

void AutoTestPage::end(){
	lcd.clear();
	motor.shutdown(true);
}

//*************************************
// Sensor test - encoder ile hedef, ekranda sensor voltaji
//*************************************
void SensorTestPage::begin(){
	lcd.clear();
	motor.begin(true);
}

void SensorTestPage::update(){
	motor.update();
	printAt(0, 0, motor.target());
	printAt(0, 1, motor.voltage());
}

void SensorTestPage::end(){
	motor.park();
	motor.shutdown(false);
}

Page mainPage(mainPageItems, mainPageSize);
Page wastegatePage(wastegatePageItems, wastegatePageSize);
ManualTestPage manualTestPage;
AutoTestPage autoTestPage;
SensorTestPage sensorTestPage;
