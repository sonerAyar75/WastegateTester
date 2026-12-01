/*
 * Item.cpp
 *
 * Created: 24.03.2024 17:59:56
 *  Author: Soner
 */ 

#include "Item.h"

Item::Item(const char* displayName, e_state_t targetState){
	_displayName = displayName;
	_targetState = targetState;
}

Item empty("                  ", _e_MAIN);


Item mainPageItems[] = {
	Item("WASTEGATE TEST  ", _e_WASTEGATE),
	Item("SENSOR TEST     ", _e_SENSOR),
	empty, empty, empty
};

Item wastegatePageItems[] = {
	Item("OTOMATiK TEST   ", _e_AUTO_TEST),
	Item("MANUEL TEST     ", _e_MANUAL_TEST),
	empty, empty, empty
};


uint8_t mainPageSize = (uint8_t) (sizeof(mainPageItems)/sizeof(Item));
uint8_t wastegatePageSize = (uint8_t) (sizeof(wastegatePageItems)/sizeof(Item));