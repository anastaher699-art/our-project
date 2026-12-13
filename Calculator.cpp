#include "Calculator.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace {

const std::size_t kMaxDigits = 16;

std::shared_ptr<BinaryOperation> makeBinary(BinaryType type) {
    switch (type) {
        case BinaryType::Add:      return std::make_shared<Add>();
        case BinaryType::Subtract: return std::make_shared<Subtract>();
        case BinaryType::Multiply: return std::make_shared<Multiply>();
        case BinaryType::Divide:   return std::make_shared<Divide>();
    }
    throw std::logic_error("Unknown binary operation");
}

std::string formatNumber(double value) {
    if (!std::isfinite(value)) {
        throw CalculatorError("Overflow");
    }
    if (value == 0.0) {
        return "0";
    }
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(16) << value;
    return out.str();
}

// "1234567.5" -> "1,234,567.5"
std::string groupThousands(const std::string& text) {
    if (text.find('e') != std::string::npos) {
        return text;
    }
    const bool negative = !text.empty() && text[0] == '-';
    const std::size_t start = negative ? 1 : 0;
    const std::size_t dot = text.find('.');
    const std::size_t intEnd = (dot == std::string::npos) ? text.size() : dot;
    const std::string integerPart = text.substr(start, intEnd - start);
    const std::string rest = text.substr(intEnd);

    std::string grouped;
    const std::size_t n = integerPart.size();
    for (std::size_t i = 0; i < n; ++i) {
        grouped.push_back(integerPart[i]);
        const std::size_t remaining = n - i - 1;
        if (remaining > 0 && remaining % 3 == 0) {
            grouped.push_back(',');
        }
    }
    return std::string(negative ? "-" : "") + grouped + rest;
}

}  // namespace

Calculator::Calculator() {
    clearAll();
}

// ------------------------------------------------------------------
// helpers
// ------------------------------------------------------------------
double Calculator::currentValue() const {
    std::istringstream in(currentText_);
    in.imbue(std::locale::classic());
    double value = 0.0;
    in >> value;
    return value;
}

std::string Calculator::operandPart() const {
    return operandText_.empty() ? formatNumber(currentValue()) : operandText_;
}

void Calculator::setValue(double value) {
    currentText_ = formatNumber(value);
    startNew_ = true;
}

void Calculator::beginEntry() {
    if (startNew_) {
        currentText_ = "0";
        startNew_ = false;
        operandText_.clear();
        if (!pending_) {
            exprDone_.clear();
        }
    }
    awaitingOperand_ = false;
}

std::size_t Calculator::digitCount() const {
    std::size_t count = 0;
    for (char c : currentText_) {
        if (c >= '0' && c <= '9') {
            ++count;
        }
    }
    return count;
}

void Calculator::fail(const std::string& message) {
    clearAll();
    hasError_ = true;
    errorMessage_ = message;
}

// ------------------------------------------------------------------
// entry
// ------------------------------------------------------------------
void Calculator::inputDigit(int digit) {
    if (digit < 0 || digit > 9) {
        return;
    }
    if (hasError_) {
        clearAll();
    }
    beginEntry();
    if (digitCount() >= kMaxDigits) {
        return;
    }
    const char c = static_cast<char>('0' + digit);
    if (currentText_ == "0") {
        currentText_ = std::string(1, c);
    } else {
        currentText_.push_back(c);
    }
}

void Calculator::inputDecimal() {
    if (hasError_) {
        clearAll();
    }
    beginEntry();
    if (currentText_.find('.') == std::string::npos) {
        currentText_.push_back('.');
    }
}

void Calculator::backspace() {
    if (hasError_ || startNew_) {
        return;
    }
    currentText_.pop_back();
    if (currentText_.empty() || currentText_ == "-" || currentText_ == "-0") {
        currentText_ = "0";
    }
}

void Calculator::clearEntry() {
    if (hasError_) {
        clearAll();
        return;
    }
    currentText_ = "0";
    startNew_ = false;
    operandText_.clear();
    awaitingOperand_ = false;
    if (!pending_) {
        exprDone_.clear();
    }
}

void Calculator::clearAll() {
    hasError_ = false;
    errorMessage_.clear();
    currentText_ = "0";
    startNew_ = true;
    previous_ = 0.0;
    lastOperand_ = 0.0;
    pending_.reset();
    lastOp_.reset();
    hasRepeat_ = false;
    awaitingOperand_ = false;
    base_.clear();
    exprDone_.clear();
    operandText_.clear();
}

// ------------------------------------------------------------------
// chained binary operations
// ------------------------------------------------------------------
void Calculator::setOperator(BinaryType type) {
    if (hasError_) {
        return;
    }
    std::shared_ptr<BinaryOperation> op = makeBinary(type);

    // Two operators in a row: the second replaces the first.
    if (pending_ && awaitingOperand_) {
        pending_ = op;
        return;
    }

    try {
        if (pending_) {
            // Chain: evaluate the pending operation step by step.
            const double result = pending_->execute(previous_, currentValue());
            base_ += " " + pending_->symbol() + " " + operandPart();
            previous_ = result;
            setValue(result);
        } else {
            previous_ = currentValue();
            base_ = operandPart();
        }
    } catch (const CalculatorError& error) {
        fail(error.what());
        return;
    }

    pending_ = op;
    awaitingOperand_ = true;
    startNew_ = true;
    operandText_.clear();
    exprDone_.clear();
    hasRepeat_ = false;
    lastOp_.reset();
}

void Calculator::equals() {
    if (hasError_) {
        return;
    }
    try {
        if (pending_) {
            const double operand = currentValue();
            const double result = pending_->execute(previous_, operand);
            exprDone_ = base_ + " " + pending_->symbol() + " " + operandPart() + " =";
            lastOp_ = pending_;
            lastOperand_ = operand;
            hasRepeat_ = true;
            pending_.reset();
            base_.clear();
            setValue(result);
        } else if (hasRepeat_ && lastOp_) {
            // Pressing = again repeats the last operation.
            const double value = currentValue();
            const double result = lastOp_->execute(value, lastOperand_);
            exprDone_ = formatNumber(value) + " " + lastOp_->symbol() + " " +
                        formatNumber(lastOperand_) + " =";
            setValue(result);
        } else {
            exprDone_ = operandPart() + " =";
            startNew_ = true;
        }
    } catch (const CalculatorError& error) {
        fail(error.what());
        return;
    }
    operandText_.clear();
    awaitingOperand_ = false;
}

// ------------------------------------------------------------------
// single-function operations
// ------------------------------------------------------------------
void Calculator::applyUnary(const UnaryOperation& operation) {
    if (hasError_) {
        return;
    }
    try {
        const double result = operation.execute(currentValue());
        const std::string resultText = formatNumber(result);
        const std::string description = operation.describe(operandPart(), resultText);
        currentText_ = resultText;
        operandText_ = description;
        startNew_ = true;
        awaitingOperand_ = false;
        if (!pending_) {
            exprDone_.clear();
        }
    } catch (const CalculatorError& error) {
        fail(error.what());
    }
}

void Calculator::reciprocal() { applyUnary(Reciprocal()); }
void Calculator::square()     { applyUnary(Square()); }
void Calculator::squareRoot() { applyUnary(SquareRoot()); }

void Calculator::negate() {
    if (hasError_) {
        return;
    }
    if (!startNew_) {
        // While typing, just flip the sign of the text (keeps "5." intact).
        if (currentText_ != "0") {
            if (currentText_[0] == '-') {
                currentText_.erase(0, 1);
            } else {
                currentText_.insert(0, "-");
            }
        }
        return;
    }
    applyUnary(Negate());
}

void Calculator::percent() {
    applyUnary(Percent(pending_ ? previous_ : 0.0));
}

// ------------------------------------------------------------------
// memory
// ------------------------------------------------------------------
void Calculator::memoryClear() {
    memory_ = 0.0;
    hasMemory_ = false;
}

void Calculator::memoryRecall() {
    if (hasError_ || !hasMemory_) {
        return;
    }
    operandText_.clear();
    awaitingOperand_ = false;
    if (!pending_) {
        exprDone_.clear();
    }
    setValue(memory_);
}

void Calculator::memoryAdd() {
    if (hasError_) {
        return;
    }
    const double value = memory_ + currentValue();
    if (!std::isfinite(value)) {
        fail("Overflow");
        return;
    }
    memory_ = value;
    hasMemory_ = true;
    startNew_ = true;
}

void Calculator::memorySubtract() {
    if (hasError_) {
        return;
    }
    const double value = memory_ - currentValue();
    if (!std::isfinite(value)) {
        fail("Overflow");
        return;
    }
    memory_ = value;
    hasMemory_ = true;
    startNew_ = true;
}

void Calculator::memoryStore() {
    if (hasError_) {
        return;
    }
    memory_ = currentValue();
    hasMemory_ = true;
    startNew_ = true;
}

// ------------------------------------------------------------------
// output
// ------------------------------------------------------------------
std::string Calculator::displayText() const {
    if (hasError_) {
        return errorMessage_;
    }
    return groupThousands(currentText_);
}

std::string Calculator::expressionText() const {
    if (hasError_) {
        return "";
    }
    if (pending_) {
        return base_ + " " + pending_->symbol() + " " + operandText_;
    }
    if (!exprDone_.empty()) {
        return exprDone_;
    }
    return operandText_;
}

std::string Calculator::memoryText() const {
    return groupThousands(formatNumber(memory_));
}
