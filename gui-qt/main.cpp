// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    gui-qt/main.cpp
 * @brief   Entry point of the WastegateTester desktop application.
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "MainWindow.h"

#include <QApplication>

/**
 * @brief  Application entry point.
 * @param  argc Argument count.
 * @param  argv Argument vector.
 * @return Exit code of the Qt event loop.
 */
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("WastegateTester");
    QApplication::setOrganizationName("TurboProgram");

    MainWindow w;
    w.show();
    return app.exec();
}
