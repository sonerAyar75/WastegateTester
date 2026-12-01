/*
 * Item.h
 *
 * Created: 24.03.2024 17:59:07
 *  Author: Soner Ayar
 */


#ifndef ITEM_H_
#define ITEM_H_

#include <stdint.h>

typedef enum {
	_e_MAIN,
	_e_WASTEGATE,
	_e_SENSOR,
	_e_AUTO_TEST,
	_e_MANUAL_TEST
}e_state_t;

// POD struct: sabit olarak (statik) baslatilir, global constructor sirasi sorunu yok.
struct Item {
	const char* _displayName;
	e_state_t _targetState;
};

extern const Item mainPageItems[];
extern const Item wastegatePageItems[];
extern const uint8_t mainPageSize;
extern const uint8_t wastegatePageSize;


#endif /* ITEM_H_ */
