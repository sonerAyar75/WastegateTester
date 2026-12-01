// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Lcd.h
 * @brief   HD44780 character LCD driver (4-bit, write-only, RW = GND).
 * @ingroup firmware_hal
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Replaces the Arduino LiquidCrystal library; the pins are defined in Board.h.
 */

#ifndef LCD_H_
#define LCD_H_

#include <stdint.h>

/** @brief Minimal HD44780 driver for the 20x4 LCD. */
class Lcd {
public:
	void begin();							///< Initialize the pins and the controller; call once after power-up.
	void clear();							///< Clear the display and home the cursor.
	void setCursor(uint8_t col, uint8_t row);	///< Move the cursor. @param col Column 0..19. @param row Row 0..3 (clamped).
	void write(uint8_t c);					///< Write one character (0xFF = full block). @param c Character code.
	void print(const char* s);				///< Write a NUL-terminated string. @param s Text.
	void print(char c) { write((uint8_t)c); }	///< Write one character. @param c Character.

private:
	void command(uint8_t c);				///< Send a command byte. @param c Command.
	void send(uint8_t value, bool isData);	///< Send a byte as two nibbles. @param value Byte. @param isData true for data (RS high), false for a command.
	void writeNibble(uint8_t nibble);		///< Put a nibble on D4..D7 and pulse E. @param nibble Low 4 bits are sent.
	void pulseEnable();						///< Generate the E strobe.
};

extern Lcd lcd;		///< The LCD instance.

#endif /* LCD_H_ */
