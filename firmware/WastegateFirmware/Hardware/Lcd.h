/*
 * Lcd.h - HD44780 karakter LCD surucusu (4 bit, sadece yazma, RW = GND).
 * Arduino LiquidCrystal yerine; pinler Board.h'de.
 */

#ifndef LCD_H_
#define LCD_H_

#include <stdint.h>

class Lcd {
public:
	void begin();							// guc verildikten sonra bir kez
	void clear();
	void setCursor(uint8_t col, uint8_t row);
	void write(uint8_t c);					// tek karakter (0xFF = dolu kutu)
	void print(const char* s);
	void print(char c) { write((uint8_t)c); }

private:
	void command(uint8_t c);
	void send(uint8_t value, bool isData);
	void writeNibble(uint8_t nibble);
	void pulseEnable();
};

extern Lcd lcd;

#endif /* LCD_H_ */
