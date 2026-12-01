#include "Board.h"
#include "Uart0.h"

#include <avr/interrupt.h>
#include <util/atomic.h>

// Boyutlar 2'nin kuvveti olmali (indeks maskeleme)
#define RX_SIZE		64
#define TX_SIZE		128
#define RX_MASK		(RX_SIZE - 1)
#define TX_MASK		(TX_SIZE - 1)

static volatile uint8_t s_rx[RX_SIZE];
static volatile uint8_t s_rxHead = 0;	// ISR yazar
static volatile uint8_t s_rxTail = 0;	// ana dongu okur
static volatile uint16_t s_rxOverflows = 0;

static volatile uint8_t s_tx[TX_SIZE];
static volatile uint8_t s_txHead = 0;	// ana dongu yazar
static volatile uint8_t s_txTail = 0;	// ISR okur

void Uart0::begin(uint32_t baud) {
	// U2X0 ile: UBRR = F_CPU / (8 * baud) - 1, yuvarlanmis
	// 115200 baud -> UBRR = 16 (%2.1 hata, Arduino ile ayni)
	uint16_t ubrr = (uint16_t)((F_CPU / 4 / baud - 1) / 2);

	uint8_t sreg = SREG;
	cli();
	UCSR0A = (1<<U2X0);
	UBRR0 = ubrr;
	UCSR0C = (1<<UCSZ01) | (1<<UCSZ00);				// 8N1
	UCSR0B = (1<<RXEN0) | (1<<TXEN0) | (1<<RXCIE0);
	s_rxHead = s_rxTail = 0;
	s_txHead = s_txTail = 0;
	SREG = sreg;
}

void Uart0::write(const uint8_t* data, uint8_t len) {
	for (uint8_t i = 0; i < len; ++i) {
		uint8_t next = (uint8_t)((s_txHead + 1) & TX_MASK);
		while (next == s_txTail) {
			// tampon dolu: kesmeler kapaliysa veri kendimiz gonderelim
			if (!(SREG & (1<<SREG_I)) && (UCSR0A & (1<<UDRE0))) {
				UDR0 = s_tx[s_txTail];
				s_txTail = (uint8_t)((s_txTail + 1) & TX_MASK);
			}
		}
		s_tx[s_txHead] = data[i];
		s_txHead = next;
		// UCSR0B'yi UDRE kesmesi de degistiriyor ve |= tek komut degil -> atomik
		ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
			UCSR0B |= (1<<UDRIE0);
		}
	}
}

int Uart0::read() {
	if (s_rxHead == s_rxTail) return -1;
	uint8_t b = s_rx[s_rxTail];
	s_rxTail = (uint8_t)((s_rxTail + 1) & RX_MASK);
	return b;
}

uint16_t Uart0::rxOverflows() {
	uint16_t v;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		v = s_rxOverflows;
	}
	return v;
}

ISR(USART0_RX_vect) {
	uint8_t b = UDR0;
	uint8_t next = (uint8_t)((s_rxHead + 1) & RX_MASK);
	if (next != s_rxTail) {
		s_rx[s_rxHead] = b;
		s_rxHead = next;
	} else {
		s_rxOverflows++;
	}
}

ISR(USART0_UDRE_vect) {
	if (s_txHead == s_txTail) {
		UCSR0B &= ~(1<<UDRIE0);		// gonderilecek yok
		return;
	}
	UDR0 = s_tx[s_txTail];
	s_txTail = (uint8_t)((s_txTail + 1) & TX_MASK);
}
