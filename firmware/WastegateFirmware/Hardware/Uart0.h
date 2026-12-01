/*
 * Uart0.h - USART0 (USB seri port) surucusu, kesmeli RX / TX tamponlari.
 * Arduino HardwareSerial yerine.
 */

#ifndef UART0_H_
#define UART0_H_

#include <stdint.h>

namespace Uart0 {
	void begin(uint32_t baud);

	// TX tamponuna yazar; tampon doluysa yer acilana kadar bekler.
	void write(const uint8_t* data, uint8_t len);

	// Bir bayt oku, yoksa -1
	int read();

	// RX tamponu tasma sayisi (teshis icin)
	uint16_t rxOverflows();
}

#endif /* UART0_H_ */
