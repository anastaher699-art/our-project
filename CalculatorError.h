#pragma once

#include <stdexcept>
#include <string>

// Thrown by the engine when an operation cannot be performed
// (division by zero, invalid input, overflow ...).
class CalculatorError : public std::runtime_error {
public:
    explicit CalculatorError(const std::string& message)
        : std::runtime_error(message) {}
};
