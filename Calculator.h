#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "Operation.h"

enum class BinaryType { Add, Subtract, Multiply, Divide };

// The calculation engine. It has no dependency on any GUI library,
// so it can be tested on its own.
class Calculator {
public:
    Calculator();

    // --- entry ---
    void inputDigit(int digit);
    void inputDecimal();
    void backspace();
    void clearEntry();   // CE
    void clearAll();     // C  (memory is kept)

    // --- chained binary operations ---
    void setOperator(BinaryType type);
    void equals();

    // --- single-function operations ---
    void reciprocal();   // 1/x
    void square();       // x^2
    void squareRoot();
    void negate();       // +/-
    void percent();

    // --- memory ---
    void memoryClear();      // MC
    void memoryRecall();     // MR
    void memoryAdd();        // M+
    void memorySubtract();   // M-
    void memoryStore();      // MS

    // --- what the GUI shows ---
    std::string displayText() const;
    std::string expressionText() const;
    std::string memoryText() const;
    bool hasError() const { return hasError_; }
    bool hasMemory() const { return hasMemory_; }

private:
    double currentValue() const;
    std::string operandPart() const;
    void setValue(double value);
    void beginEntry();
    std::size_t digitCount() const;
    void applyUnary(const UnaryOperation& operation);
    void fail(const std::string& message);

    std::string currentText_ = "0";   // the number on the display
    std::string operandText_;         // e.g. "sqr(3)" when a unary op was applied
    std::string base_;                // expression before the pending operator
    std::string exprDone_;            // e.g. "5 + 3 =" after equals
    std::string errorMessage_;

    double previous_ = 0.0;
    double lastOperand_ = 0.0;
    double memory_ = 0.0;

    std::shared_ptr<BinaryOperation> pending_;
    std::shared_ptr<BinaryOperation> lastOp_;

    bool startNew_ = true;          // next digit starts a new number
    bool awaitingOperand_ = false;  // an operator was just pressed
    bool hasRepeat_ = false;        // pressing = again repeats lastOp_
    bool hasError_ = false;
    bool hasMemory_ = false;
};
