#include "SysTick.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

static volatile uint32_t s_millis = 0;

void SysTick::begin() {
	uint8_t sreg = SREG;
	cli();
	// Timer2 CTC (WGM21), prescaler 64: 16 MHz / 64 / 250 = 1 kHz
	TCCR2A = (1<<WGM21);
	TCCR2B = (1<<CS22);
	OCR2A = 249;
	TCNT2 = 0;
	TIMSK2 = (1<<OCIE2A);
	SREG = sreg;
}

uint32_t SysTick::millis() {
	uint32_t m;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		m = s_millis;
	}
	return m;
}

ISR(TIMER2_COMPA_vect) {
	s_millis++;
}
