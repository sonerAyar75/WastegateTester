/*
 * SysTick.h - Timer2 ile 1 ms zaman tabani.
 *
 * Uygulama zamanlamasi (kontrol dongusu, telemetri, LCD yenileme) bunu kullanir.
 */

#ifndef SYSTICK_H_
#define SYSTICK_H_

#include <stdint.h>

namespace SysTick {
	void begin();			// Timer2 CTC, 1 kHz
	uint32_t millis();		// atomik okuma
}

#endif /* SYSTICK_H_ */
