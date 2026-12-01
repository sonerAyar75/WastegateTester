#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("WastegateTester");
    QApplication::setOrganizationName("TurboProgram");

    MainWindow w;
    w.show();
    return app.exec();
}
