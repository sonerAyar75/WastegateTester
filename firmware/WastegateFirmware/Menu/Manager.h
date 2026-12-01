// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Manager.h
 * @brief   Main loop, button handling and menu navigation.
 * @ingroup firmware_menu
 *
 * @author    Soner Ayar
 * @date      Created 24.03.2024
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Main loop: serial port -> App, App::poll(), buttons -> menu / App, LCD.
 */


#ifndef MANAGER_H_
#define MANAGER_H_

#include "Page.h"
#include "../Hardware/AvrHal.h"

#define PAGE_STACK_SIZE	3	///< Maximum menu nesting depth.

/** @brief Button event. */
typedef enum {
	_btn_NONE = 0,	///< No event.
	_btn_LEFT,		///< Left button released (back / stop test).
	_btn_UP,		///< Up button released.
	_btn_DOWN,		///< Down button released.
	_btn_RIGHT		///< Right button released (select).
}e_button_t;

/**
 * @brief Runs the firmware main loop and the LCD menu.
 *
 * Interrupts only record events and measurements; all work is done in the
 * main loop inside start(). The test screen follows the application state,
 * so it appears no matter whether the test was started from the LCD or from
 * the PC.
 */
class Manager {
	public:
	/** @brief Create the manager. @param hal Board HAL. @param app Shared application. */
	Manager(AvrHal& hal, wtfw::App& app);
	/** @brief Initialize the hardware and enter the main loop (never returns). @param root Root menu page. */
	void start(Page* root);
	/** @brief Called from the Timer5 ISR: only samples the buttons. */
	void onTimerTick();

	private:
	void init_buttons();	///< Configure the button pins as inputs.
	void init_timer5();		///< Timer5 CTC at 62.5 Hz for button sampling.
	void infoScreen();		///< Show the start-up splash screen with a progress bar.

	uint8_t takeEvent();				///< Pending #e_button_t event, cleared atomically.
	void handleEvent(uint8_t ev);		///< Handle a button event. @param ev #e_button_t.
	void syncWithApp();					///< Switch between menu and test screen to match the App state.
	TestPage* viewForMode(uint8_t mode);	///< @param mode #wt_mode_t. @return Test screen for the mode.

	void up();					///< Menu: cursor up.
	void down();				///< Menu: cursor down.
	void left();				///< Menu: back one level (or reset the cursor on the root page).
	void right();				///< Menu: activate the selected item.
	void push(Page* page);		///< Push a page onto the menu stack. @param page Page to show.
	/** @brief Page on top of the menu stack. @return Current page. */
	Page* current() { return _stack[_depth - 1]; }

	AvrHal&    _hal;		///< Board HAL.
	wtfw::App& _app;		///< Shared application.

	Page*     _stack[PAGE_STACK_SIZE];	///< Menu stack.
	uint8_t   _depth;					///< Number of pages on the stack.
	TestPage* _activeView;		///< Screen shown while a test runs (0: menu).
	uint32_t  _lastRefresh;		///< Time of the last test screen refresh, ms.

	volatile uint8_t _event;	///< Pending button event (written by the ISR).
	uint8_t _lastButtons;		///< Button bitmap of the previous sample.
};

extern Manager manager;		///< The manager instance (used by the Timer5 ISR).



#endif /* MANAGER_H_ */
