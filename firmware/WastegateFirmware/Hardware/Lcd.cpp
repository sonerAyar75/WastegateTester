#include "Board.h"
#include "Lcd.h"

#include <util/delay.h>

Lcd lcd;

// HD44780 komutlari
#define LCD_CLEAR			0x01
#define LCD_ENTRY_MODE		0x06	// artan adres, kaydirma yok
#define LCD_DISPLAY_ON		0x0C	// ekran acik, imlec kapali
#define LCD_FUNCTION_4BIT	0x28	// 4 bit, 2+ satir, 5x8
#define LCD_SET_DDRAM		0x80

void Lcd::begin() {
	BIT_SET(LCD_RS_DDR, LCD_RS_BIT);
	BIT_SET(LCD_E_DDR,  LCD_E_BIT);
	BIT_SET(LCD_D4_DDR, LCD_D4_BIT);
	BIT_SET(LCD_D5_DDR, LCD_D5_BIT);
	BIT_SET(LCD_D6_DDR, LCD_D6_BIT);
	BIT_SET(LCD_D7_DDR, LCD_D7_BIT);

	BIT_CLR(LCD_RS_PORT, LCD_RS_BIT);
	BIT_CLR(LCD_E_PORT,  LCD_E_BIT);

	// Datasheet: guc geldikten sonra >40 ms bekle, 8 bit modunda 3 kez 0x3, sonra 0x2 ile 4 bit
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
	_delay_ms(2);		// clear ~1.52 ms surer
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
	_delay_us(50);		// komutlarin cogu ~37 us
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
	_delay_us(1);		// E darbesi >= 450 ns
	BIT_CLR(LCD_E_PORT, LCD_E_BIT);
	_delay_us(1);
}
