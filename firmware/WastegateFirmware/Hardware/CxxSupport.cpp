/*
 * CxxSupport.cpp - C++ calisma zamaninin AVR'de eksik kalan parcasi.
 * (Eskiden Arduino cekirdegindeki abi.cpp sagliyordu.)
 *
 * Saf sanal (pure virtual) fonksiyonu olan siniflar (wtfw::Hal) icin derleyici
 * bu fonksiyona referans verir; normalde hic cagrilmaz.
 */

#include <avr/interrupt.h>

extern "C" void __cxa_pure_virtual() {
	cli();
	for (;;) {}
}
