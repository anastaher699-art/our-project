#pragma once

#include <QString>

class Calculator;

// Maps key presses to the same engine calls the buttons use.
class KeyboardHandler {
public:
    explicit KeyboardHandler(Calculator& engine);

    // Returns true when the key was used by the calculator.
    bool handleKey(int key, const QString& text);

private:
    Calculator& engine_;
};
