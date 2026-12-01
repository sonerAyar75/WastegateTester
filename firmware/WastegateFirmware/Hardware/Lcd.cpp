// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Lcd.cpp
 * @brief   Implementation of the HD44780 LCD driver.
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "Board.h"
#include "Lcd.h"

#include <util/delay.h>

Lcd lcd;

/** @name HD44780 commands
 * @{ */
#define LCD_CLEAR			0x01	///< Clear display.
#define LCD_ENTRY_MODE		0x06	///< Increment address, no display shift.
#define LCD_DISPLAY_ON		0x0C	///< Display on, cursor off.
#define LCD_FUNCTION_4BIT	0x28	///< 4-bit bus, 2+ lines, 5x8 font.
#define LCD_SET_DDRAM		0x80	///< Set DDRAM address (OR with the address).
/** @} */

void Lcd::begin() {
	BIT_SET(LCD_RS_DDR, LCD_RS_BIT);
	BIT_SET(LCD_E_DDR,  LCD_E_BIT);
	BIT_SET(LCD_D4_DDR, LCD_D4_BIT);
	BIT_SET(LCD_D5_DDR, LCD_D5_BIT);
	BIT_SET(LCD_D6_DDR, LCD_D6_BIT);
	BIT_SET(LCD_D7_DDR, LCD_D7_BIT);

	BIT_CLR(LCD_RS_PORT, LCD_RS_BIT);
	BIT_CLR(LCD_E_PORT,  LCD_E_BIT);

	// Datasheet: wait >40 ms after power-up, send 0x3 three times in 8-bit mode, then 0x2 for 4-bit
	_delay_ms(50);
	writeNibble(0x03); _delay_ms(5);
	writeNibble(0x03); _delay_us(150);
	writeNibble(0x03); _delay_us(150);
	writeNibble(0x02); _delay_us(150);

	command(LCD_FUNCTION_4BIT);
	command(LCD_DISPLAY_ON);
	clear();
	command(LCD_ENTRY_MODE);
}

void Lcd::clear() {
	command(LCD_CLEAR);
	_delay_ms(2);		// clear takes ~1.52 ms
}

void Lcd::setCursor(uint8_t col, uint8_t row) {
	static const uint8_t rowOffset[4] = { 0x00, 0x40, 0x14, 0x54 };	// 20x4
	if (row >= LCD_ROWS) row = LCD_ROWS - 1;
	command((uint8_t)(LCD_SET_DDRAM | (rowOffset[row] + col)));
}

void Lcd::write(uint8_t c) {
	send(c, true);
}

void Lcd::print(const char* s) {
	while (*s) write((uint8_t)*s++);
}

void Lcd::command(uint8_t c) {
	send(c, false);
}

void Lcd::send(uint8_t value, bool isData) {
	if (isData) BIT_SET(LCD_RS_PORT, LCD_RS_BIT);
	else        BIT_CLR(LCD_RS_PORT, LCD_RS_BIT);
	writeNibble(value >> 4);
	writeNibble(value & 0x0F);
	_delay_us(50);		// most commands take ~37 us
}

void Lcd::writeNibble(uint8_t n) {
	if (n & 0x01) BIT_SET(LCD_D4_PORT, LCD_D4_BIT); else BIT_CLR(LCD_D4_PORT, LCD_D4_BIT);
	if (n & 0x02) BIT_SET(LCD_D5_PORT, LCD_D5_BIT); else BIT_CLR(LCD_D5_PORT, LCD_D5_BIT);
	if (n & 0x04) BIT_SET(LCD_D6_PORT, LCD_D6_BIT); else BIT_CLR(LCD_D6_PORT, LCD_D6_BIT);
	if (n & 0x08) BIT_SET(LCD_D7_PORT, LCD_D7_BIT); else BIT_CLR(LCD_D7_PORT, LCD_D7_BIT);
	pulseEnable();
}

void Lcd::pulseEnable() {
	BIT_SET(LCD_E_PORT, LCD_E_BIT);
	_delay_us(1);		// E pulse >= 450 ns
	BIT_CLR(LCD_E_PORT, LCD_E_BIT);
	_delay_us(1);
}
