/*
 * Board.h
 *
 * Arduino Mega 2560 kartinin pin ve donanim tanimlari - tek yer.
 * Arduino kutuphanesi KULLANILMAZ: pinler dogrudan AVR port / bit olarak tanimlidir.
 * Parantez icindeki "Dxx" / "Axx" kart uzerindeki Arduino pin etiketleridir (baglanti icin).
 *
 * Davranis ayarlari (PID, zamanlama, hedef araligi) burada DEGIL:
 * ../../firmware-app/wt_fw_config.h
 */

#ifndef BOARD_H_
#define BOARD_H_

#ifndef F_CPU
#define F_CPU	16000000UL
#endif

#include <avr/io.h>
#include <stdint.h>

/*----------------------------------------------------------------------------
 * Bit yardimcilari
 * Not: PORTH/J/K genisletilmis I/O alanindadir; |= / &= atomik degildir.
 * Bu pinlerin cikislarini sadece ana dongu degistirir, kesmeler sadece okur.
 *--------------------------------------------------------------------------*/
#define BIT_SET(reg, bit)	((reg) |= (uint8_t)(1u << (bit)))
#define BIT_CLR(reg, bit)	((reg) &= (uint8_t)~(1u << (bit)))
#define BIT_GET(reg, bit)	(((reg) >> (bit)) & 1u)

/*----------------------------------------------------------------------------
 * Seri port (UART0 = USB)
 *--------------------------------------------------------------------------*/
#define SERIAL_BAUD		115200UL

/*----------------------------------------------------------------------------
 * Butonlar (aktif HIGH, dis pull-down gerekli)
 *--------------------------------------------------------------------------*/
#define BTN_LEFT_PIN	PINJ		// D14 - PJ1
#define BTN_LEFT_DDR	DDRJ
#define BTN_LEFT_BIT	1

#define BTN_UP_PIN		PINJ		// D15 - PJ0
#define BTN_UP_DDR		DDRJ
#define BTN_UP_BIT		0

#define BTN_DOWN_PIN	PINH		// D16 - PH1
#define BTN_DOWN_DDR	DDRH
#define BTN_DOWN_BIT	1

#define BTN_RIGHT_PIN	PINH		// D17 - PH0
#define BTN_RIGHT_DDR	DDRH
#define BTN_RIGHT_BIT	0

/*----------------------------------------------------------------------------
 * L298N (iki kopru paralel: IN1=IN3, IN2=IN4) - hepsi PORTK uzerinde
 *--------------------------------------------------------------------------*/
#define MOTOR_IN_PORT	PORTK
#define MOTOR_IN_DDR	DDRK
#define MOTOR_IN1_BIT	1			// A9  - PK1
#define MOTOR_IN2_BIT	2			// A10 - PK2
#define MOTOR_IN3_BIT	3			// A11 - PK3
#define MOTOR_IN4_BIT	4			// A12 - PK4
#define MOTOR_IN_MASK	((1<<MOTOR_IN1_BIT)|(1<<MOTOR_IN2_BIT)|(1<<MOTOR_IN3_BIT)|(1<<MOTOR_IN4_BIT))

#define MOTOR_EN_DDR	DDRB		// D12 - PB6 / OC1B (ENA + ENB)
#define MOTOR_EN_BIT	6

/*----------------------------------------------------------------------------
 * Pozisyon sensoru
 *--------------------------------------------------------------------------*/
#define SENSOR_ADC_CHANNEL	0		// A0 - PF0 / ADC0

/*----------------------------------------------------------------------------
 * Encoder (CLK = INT1)
 *--------------------------------------------------------------------------*/
#define ENC_PIN			PIND
#define ENC_DDR			DDRD
#define ENC_CLK_BIT		1			// D20 - PD1 / INT1
#define ENC_DT_BIT		2			// D19 - PD2

/*----------------------------------------------------------------------------
 * LCD 20x4 (HD44780, 4 bit, RW = GND)
 *--------------------------------------------------------------------------*/
#define LCD_RS_PORT		PORTH		// D6  - PH3
#define LCD_RS_DDR		DDRH
#define LCD_RS_BIT		3

#define LCD_E_PORT		PORTE		// D5  - PE3
#define LCD_E_DDR		DDRE
#define LCD_E_BIT		3

#define LCD_D4_PORT		PORTH		// D7  - PH4
#define LCD_D4_DDR		DDRH
#define LCD_D4_BIT		4

#define LCD_D5_PORT		PORTH		// D8  - PH5
#define LCD_D5_DDR		DDRH
#define LCD_D5_BIT		5

#define LCD_D6_PORT		PORTH		// D9  - PH6
#define LCD_D6_DDR		DDRH
#define LCD_D6_BIT		6

#define LCD_D7_PORT		PORTB		// D10 - PB4
#define LCD_D7_DDR		DDRB
#define LCD_D7_BIT		4

#define LCD_COLS		20
#define LCD_ROWS		4

//LCD test ekrani yenileme periyodu (ms) - kontrol dongusunu yavaslatmamak icin
#define LCD_REFRESH_MS	150

/*----------------------------------------------------------------------------
 * PWM - Timer1 mode 9 (phase & frequency correct), prescaler 1
 *   f = F_CPU / (2 * TOP)  ->  TOP = F_CPU / (2 * f)
 *--------------------------------------------------------------------------*/
#define PWM_FREQ_HZ		20000UL
#define PWM_TOP			((uint16_t)(F_CPU / (2UL * PWM_FREQ_HZ)))	// = 400
#define PWM_PERCENT_MAX	100
#define PWM_PERCENT_TO_DUTY(p)	((uint16_t)(((uint32_t)(p) * PWM_TOP) / PWM_PERCENT_MAX))

//ADC ortalamasi (yayinlanan her deger icin ornek sayisi, 2'nin kuvveti)
#define ADC_AVG_SHIFT	4
#define ADC_AVG_COUNT	(1<<ADC_AVG_SHIFT)

#endif /* BOARD_H_ */
