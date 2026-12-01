// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Item.h
 * @brief   Menu items and the menu tables.
 * @ingroup firmware_menu
 *
 * @author    Soner Ayar
 * @date      Created 24.03.2024
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */


#ifndef ITEM_H_
#define ITEM_H_

#include <stdint.h>

/** @brief Action performed when a menu item is selected. */
typedef enum {
	_e_MAIN,			/**< Go to the main menu. */
	_e_WASTEGATE,		/**< Open the wastegate test menu. */
	_e_SENSOR,			/**< Start the sensor test. */
	_e_AUTO_TEST,		/**< Start the automatic wastegate test. */
	_e_MANUAL_TEST		/**< Start the manual wastegate test. */
}e_state_t;

/**
 * @brief One menu entry.
 *
 * A POD struct, so the tables are initialized statically and there is no
 * global constructor ordering problem.
 */
struct Item {
	const char* _displayName;	/**< Text shown on the LCD (padded to the line width). */
	e_state_t _targetState;		/**< Action when the item is selected. */
};

extern const Item mainPageItems[];		/**< Entries of the main menu. */
extern const Item wastegatePageItems[];	/**< Entries of the wastegate test menu. */
extern const uint8_t mainPageSize;		/**< Number of entries in #mainPageItems. */
extern const uint8_t wastegatePageSize;	/**< Number of entries in #wastegatePageItems. */


#endif /* ITEM_H_ */
