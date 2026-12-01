// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Item.cpp
 * @brief   Menu tables.
 * @ingroup firmware_menu
 *
 * @author    Soner Ayar
 * @date      Created 24.03.2024
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "Item.h"

#define ARRAY_SIZE(a)	((uint8_t)(sizeof(a)/sizeof((a)[0])))	///< Number of elements of a static array.

// "empty" filler entries are no longer needed; Page::show leaves unused rows blank itself.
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
