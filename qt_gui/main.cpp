#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    MainWindow window;
    window.setWindowTitle("GenomicStreamEngine - Qt6 GUI");
    window.resize(1000, 700);
    window.show();
    
    return app.exec();
}
