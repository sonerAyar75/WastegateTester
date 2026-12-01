// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Page.h
 * @brief   Menu pages and test screens.
 * @ingroup firmware_menu
 *
 * @author    Soner Ayar
 * @date      Created 24.03.2024
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Test screens only @b display information; the test itself is run by the
 * shared application layer (wtfw::App). This way a test can be started from
 * the LCD as well as from the PC.
 */


#ifndef PAGE_H_
#define PAGE_H_

#include <stdint.h>
#include "Item.h"
#include "../Hardware/Board.h"
#include "../Hardware/Lcd.h"
#include "../../../firmware-app/App.h"

/**
 * @brief Menu page: a scrollable list of items with a cursor.
 */
class Page{
	public:
	/** @brief Create a page. @param items Item table. @param size Number of items. */
	Page(const Item* items, uint8_t size);
	void up();			///< Move the cursor up and redraw.
	void down();		///< Move the cursor down (scrolling if needed) and redraw.
	void reset();		///< Put the cursor back on the first item.
	void show();		///< Draw the visible part of the list.
	/** @brief Item under the cursor. @return Reference to the selected item. */
	const Item& currentItem() const { return _items[_index]; }

	private:
	const Item* _items;		///< Item table.
	uint8_t _size;			///< Number of items.
	uint8_t _index;		///< Selected item.
	uint8_t _top;		///< Item shown on the first LCD row.
};

/**
 * @brief Test screen: shows the state of the App.
 *
 * Lines are overwritten in place, so the display does not flicker.
 */
class TestPage{
	public:
	/** @brief Create a test screen. @param title Text of the first line. */
	explicit TestPage(const char* title);
	/** @brief Redraw all four lines from the application state. @param app Application. */
	void show(const wtfw::App& app);

	protected:
	/** @brief Draw the 4th line (PWM and drive state by default). @param app Application. */
	virtual void printDetail(const wtfw::App& app);
	/** @brief Write a full line, padding with spaces. @param row LCD row. @param text Text (truncated to the line width). */
	void printLine(uint8_t row, const char* text);

	private:
	const char* _title;		///< Title shown on the first line.
};

/** @brief Test screen of the sensor test; the 4th line shows the sensor voltage. */
class SensorTestPage : public TestPage{
	public:
	SensorTestPage();		///< Create the screen with the title "SENSOR TEST".

	protected:
	/** @brief Draw the sensor voltage on the 4th line. @param app Application. */
	void printDetail(const wtfw::App& app);
};

extern Page mainPage;					///< Main menu.
extern Page wastegatePage;				///< Wastegate test menu.
extern TestPage manualTestPage;			///< Screen of the manual test.
extern TestPage autoTestPage;			///< Screen of the automatic test.
extern SensorTestPage sensorTestPage;	///< Screen of the sensor test.

#endif /* PAGE_H_ */
