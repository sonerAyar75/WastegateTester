// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    firmware/WastegateFirmware/main.cpp
 * @brief   Firmware entry point of the Wastegate & Sensor Tester (firmware 2.x, serial port + LCD menu).
 * @ingroup firmware
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Layers:
 *  - @c firmware-app/ (shared): wtfw::App (protocol and test flow) and
 *    wtfw::PositionController (PID).
 *  - @c Hardware/AvrHal: connects the App to the hardware of this board.
 *  - @c Menu/: LCD menu and test screens that display and control the App.
 */

#include "Menu/Manager.h"

AvrHal    hal;				///< Hardware abstraction of the Arduino Mega 2560 board.
wtfw::App app(hal);			///< Shared application (protocol, test flow, PID).
Manager   manager(hal, app);	///< LCD menu and main loop.

/**
 * @brief  Firmware entry point.
 * @return Never returns; the main loop runs inside Manager::start().
 */
int main(){

	manager.start(&mainPage);	//the main loop runs inside Manager::start and never returns

	return 0;
}
