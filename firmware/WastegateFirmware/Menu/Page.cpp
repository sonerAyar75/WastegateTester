// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Page.cpp
 * @brief   Implementation of the menu pages and test screens.
 * @ingroup firmware_menu
 *
 * @author    Soner Ayar
 * @date      Created 24.03.2024
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "Page.h"
#include <stdio.h>
#include <string.h>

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
// TestPage
//*************************************
/**
 * @brief  Short LCD name of a drive state.
 * @param  d #wt_drive_t value.
 * @return Static string ("Fren" = brake, "Serbest" = coast).
 */
static const char* driveName(uint8_t d){
	switch(d){
		case WT_DRIVE_CW:    return "CW";
		case WT_DRIVE_CCW:   return "CCW";
		case WT_DRIVE_BRAKE: return "Fren";
		default:             return "Serbest";
	}
}

TestPage::TestPage(const char* title){
	_title = title;
}

void TestPage::printLine(uint8_t row, const char* text){
	char buf[LCD_COLS + 1];
	uint8_t n = (uint8_t)strlen(text);
	if(n > LCD_COLS) n = LCD_COLS;
	memcpy(buf, text, n);
	memset(buf + n, ' ', LCD_COLS - n);	//erase leftovers of the previous text
	buf[LCD_COLS] = 0;
	lcd.setCursor(0, row);
	lcd.print(buf);
}

void TestPage::show(const wtfw::App& app){
	char buf[LCD_COLS + 1];

	if(app.state() == WT_STATE_PARKING) printLine(0, "PARK EDILIYOR...");
	else printLine(0, _title);

	int16_t t = app.targetX10();
	snprintf(buf, sizeof(buf), "Hedef : %3d.%d %%", t / 10, t % 10);
	printLine(1, buf);

	int16_t p = app.positionX10();
	snprintf(buf, sizeof(buf), "Konum : %3d.%d %%", p / 10, p % 10);
	printLine(2, buf);

	printDetail(app);
}

void TestPage::printDetail(const wtfw::App& app){
	char buf[LCD_COLS + 1];
	snprintf(buf, sizeof(buf), "PWM %3u%% %s", app.pwmPercent(), driveName(app.drive()));
	printLine(3, buf);
}

SensorTestPage::SensorTestPage() : TestPage("SENSOR TEST"){}

void SensorTestPage::printDetail(const wtfw::App& app){
	char buf[LCD_COLS + 1];
	uint16_t mv = app.sensorMilliVolt();
	snprintf(buf, sizeof(buf), "Sensor: %u.%03u V", mv / 1000, mv % 1000);
	printLine(3, buf);
}

Page mainPage(mainPageItems, mainPageSize);					///< Main menu.
Page wastegatePage(wastegatePageItems, wastegatePageSize);	///< Wastegate test menu.
TestPage manualTestPage("MANUEL TEST");					///< Screen of the manual test.
TestPage autoTestPage("OTOMATIK TEST");					///< Screen of the automatic test.
SensorTestPage sensorTestPage;							///< Screen of the sensor test.
