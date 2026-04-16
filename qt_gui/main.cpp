#include <QApplication>
#include "MainWindow.h"
#include <iostream>
#include <exception>

int main(int argc, char *argv[]) {
    try {
        QApplication app(argc, argv);

        MainWindow window;
        window.setWindowTitle("GenomicStreamEngine - Qt6 GUI");
        window.resize(1000, 700);
        window.show();

        return app.exec();
    } catch (const std::exception& e) {
        std::cerr << "Exception caught: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown exception caught" << std::endl;
        return 1;
    }
}
