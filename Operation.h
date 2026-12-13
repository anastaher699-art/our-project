#pragma once

#include <cmath>
#include <string>

#include "CalculatorError.h"

// ---------------------------------------------------------------
// Abstract base class: every operation is used through this type.
// Symbols are UTF-8 encoded std::string values.
// ---------------------------------------------------------------
class Operation {
public:
    virtual ~Operation() = default;
    virtual std::string symbol() const = 0;
};

// ---------------------------------------------------------------
// Binary operations: need two operands (a op b)
// ---------------------------------------------------------------
class BinaryOperation : public Operation {
public:
    virtual double execute(double a, double b) const = 0;
};

class Add : public BinaryOperation {
public:
    std::string symbol() const override { return "+"; }
    double execute(double a, double b) const override { return a + b; }
};

class Subtract : public BinaryOperation {
public:
    std::string symbol() const override { return "\xE2\x88\x92"; }  // U+2212
    double execute(double a, double b) const override { return a - b; }
};

class Multiply : public BinaryOperation {
public:
    std::string symbol() const override { return "\xC3\x97"; }  // U+00D7
    double execute(double a, double b) const override { return a * b; }
};

class Divide : public BinaryOperation {
public:
    std::string symbol() const override { return "\xC3\xB7"; }  // U+00F7
    double execute(double a, double b) const override {
        if (b == 0.0) {
            if (a == 0.0) {
                throw CalculatorError("Result is undefined");
            }
            throw CalculatorError("Cannot divide by zero");
        }
        return a / b;
    }
};

// ---------------------------------------------------------------
// Unary operations: work on the current value alone
// ---------------------------------------------------------------
class UnaryOperation : public Operation {
public:
    virtual double execute(double a) const = 0;

    // Text shown on the expression line, e.g.  sqr(5)
    virtual std::string describe(const std::string& operand,
                                 const std::string& /*result*/) const {
        return symbol() + "(" + operand + ")";
    }
};

class Reciprocal : public UnaryOperation {
public:
    std::string symbol() const override { return "1/"; }
    double execute(double a) const override {
        if (a == 0.0) {
            throw CalculatorError("Cannot divide by zero");
        }
        return 1.0 / a;
    }
};

class Square : public UnaryOperation {
public:
    std::string symbol() const override { return "sqr"; }
    double execute(double a) const override { return a * a; }
};

class SquareRoot : public UnaryOperation {
public:
    std::string symbol() const override { return "\xE2\x88\x9A"; }  // U+221A
    double execute(double a) const override {
        if (a < 0.0) {
            throw CalculatorError("Invalid input");
        }
        return std::sqrt(a);
    }
};

class Negate : public UnaryOperation {
public:
    std::string symbol() const override { return "negate"; }
    double execute(double a) const override { return -a; }
};

// Percent behaves like the Windows calculator:
//   with a pending operation  ->  base * a / 100   (e.g. 200 + 10% = 20)
//   without one               ->  0
class Percent : public UnaryOperation {
public:
    explicit Percent(double base) : base_(base) {}
    std::string symbol() const override { return "%"; }
    double execute(double a) const override { return base_ * a / 100.0; }
    std::string describe(const std::string& /*operand*/,
                         const std::string& result) const override {
        return result;
    }

private:
    double base_;
};
