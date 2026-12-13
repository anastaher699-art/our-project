#include "KeyboardHandler.h"

#include <QChar>

#include "Calculator.h"

KeyboardHandler::KeyboardHandler(Calculator& engine) : engine_(engine) {}

bool KeyboardHandler::handleKey(int key, const QString& text) {
    switch (key) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            engine_.equals();
            return true;
        case Qt::Key_Backspace:
            engine_.backspace();
            return true;
        case Qt::Key_Delete:
            engine_.clearEntry();
            return true;
        case Qt::Key_Escape:
            engine_.clearAll();
            return true;
        default:
            break;
    }

    if (text.isEmpty()) {
        return false;
    }

    const ushort u = text.at(0).unicode();
    if (u >= '0' && u <= '9') {
        engine_.inputDigit(static_cast<int>(u - '0'));
        return true;
    }

    switch (u) {
        case '.':
        case ',':
            engine_.inputDecimal();
            return true;
        case '+':
            engine_.setOperator(BinaryType::Add);
            return true;
        case '-':
            engine_.setOperator(BinaryType::Subtract);
            return true;
        case '*':
            engine_.setOperator(BinaryType::Multiply);
            return true;
        case '/':
            engine_.setOperator(BinaryType::Divide);
            return true;
        case '=':
            engine_.equals();
            return true;
        case '%':
            engine_.percent();
            return true;
        default:
            return false;
    }
}
