#include <QApplication>

#include "CalculatorGUI.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    CalculatorGUI window;
    window.show();
    return app.exec();
}
