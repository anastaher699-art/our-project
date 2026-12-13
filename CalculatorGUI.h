#pragma once

#include <functional>

#include <QWidget>

#include "Calculator.h"
#include "KeyboardHandler.h"

class QKeyEvent;
class QLabel;
class QPushButton;

// Window, display, button grid and event handlers.
// All calculations are delegated to the Calculator engine.
class CalculatorGUI : public QWidget {
public:
    explicit CalculatorGUI(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void buildUi();
    void refresh();
    void showMemory();
    QPushButton* createButton(const QString& text, const char* role,
                              const std::function<void()>& action);

    Calculator engine_;
    KeyboardHandler keyboard_;

    QLabel* expressionLabel_ = nullptr;
    QLabel* displayLabel_ = nullptr;
    QPushButton* memoryClearButton_ = nullptr;
    QPushButton* memoryRecallButton_ = nullptr;
    QPushButton* memoryListButton_ = nullptr;
};
