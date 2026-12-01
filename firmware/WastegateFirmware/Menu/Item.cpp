/*
 * Item.cpp
 *
 * Created: 24.03.2024 17:59:56
 *  Author: Soner
 */

#include "Item.h"

#define ARRAY_SIZE(a)	((uint8_t)(sizeof(a)/sizeof((a)[0])))

// Bos "empty" dolgu elemanlarina artik gerek yok; Page::show bos satirlari kendisi birakiyor.
const Item mainPageItems[] = {
	{ "WASTEGATE TEST  ", _e_WASTEGATE },
	{ "SENSOR TEST     ", _e_SENSOR }
};

const Item wastegatePageItems[] = {
	{ "OTOMATiK TEST   ", _e_AUTO_TEST },
	{ "MANUEL TEST     ", _e_MANUAL_TEST }
};

const uint8_t mainPageSize = ARRAY_SIZE(mainPageItems);
const uint8_t wastegatePageSize = ARRAY_SIZE(wastegatePageItems);
