/*
 * Board.h
 *
 * Donanim pinleri ve sabitleri tek yerde.
 * (Eskiden Page.h icindeydi; menu kodu ile donanim tanimlari ayrildi.)
 */

#ifndef BOARD_H_
#define BOARD_H_

#ifndef F_CPU
#define F_CPU	16000000UL
#endif

#include "../include/Arduino.h"

//Buttons (active HIGH)
#define btnLEFT		14
#define btnUP		15
#define btnDOWN		16
#define btnRIGHT	17

//L298N
#define motorIN1	A9
#define motorIN2	A10
#define motorIN3	A11
#define motorIN4	A12
#define motorEN		12 //PWM - OC1B
#define motorPOT	A0

//driveMotor() -> limiting the min PWM
#define PWM_BRAKE_LIMIT	25

//Encoder (CLK = INT1)
#define ENCODER_CLK		20
#define ENCODER_DT		19

#define ENCODER_MIN		20
#define ENCODER_MAX		95
#define ENCODER_MID		(ENCODER_MIN + ((ENCODER_MAX-ENCODER_MIN)/2))

//Frequency
// Timer1 mode 9 (phase & frequency correct), prescaler 1:
//   f = F_CPU / (2 * TOP)  ->  TOP = F_CPU / (2 * f)
// 20 kHz: duyulabilir sesin ustu, L298N icin guvenli (~40 kHz'e kadar onerilir)
#define PWM_FREQ_HZ		20000UL
#define PWM_TOP			((uint16_t)(F_CPU / (2UL * PWM_FREQ_HZ)))	// = 400
#define PWM_FREQ		OCR1A	// TOP register

//PWM Duty
// PID cikisi yuzde (0..100) olarak hesaplanir, OCR1B'ye TOP'a olceklenerek yazilir.
#define PWM_DUTY		OCR1B
#define PWM_PERCENT_MAX	100
#define PWM_PERCENT_TO_DUTY(p)	((uint16_t)(((uint32_t)(p) * PWM_TOP) / PWM_PERCENT_MAX))

//Motor
#define MOTOR_CW		1
#define MOTOR_CCW		-1
#define MOTOR_STOP		0

//P.I.D
#define DELTA_TIME		10

//ADC averaging (samples per published value, power of 2)
#define ADC_AVG_SHIFT	4
#define ADC_AVG_COUNT	(1<<ADC_AVG_SHIFT)

//LCD
#define lcd_RS	6
#define lcd_EN	5
#define lcd_D4	7
#define lcd_D5	8
#define lcd_D6	9
#define lcd_D7	10

#define LCD_COLS	20
#define LCD_ROWS	4

#endif /* BOARD_H_ */
