// Engine tests: chain operations, single functions, division by zero, ...
// Build:  g++ -std=c++17 -Wall -Wextra tests.cpp Calculator.cpp -o tests
#include <iostream>
#include <string>

#include "Calculator.h"

static int g_total = 0;
static int g_failures = 0;

#define CHECK_EQ(actual, expected)                                          \
    do {                                                                    \
        ++g_total;                                                          \
        const std::string a_ = (actual);                                    \
        const std::string e_ = (expected);                                  \
        if (a_ != e_) {                                                     \
            ++g_failures;                                                   \
            std::cout << "FAIL line " << __LINE__ << ": expected [" << e_   \
                      << "] got [" << a_ << "]\n";                          \
        }                                                                   \
    } while (0)

static const std::string MUL = "\xC3\x97";
static const std::string DIV = "\xC3\xB7";
static const std::string MINUS = "\xE2\x88\x92";
static const std::string ROOT = "\xE2\x88\x9A";

static void typeNumber(Calculator& c, const std::string& text) {
    for (char ch : text) {
        if (ch == '.') {
            c.inputDecimal();
        } else {
            c.inputDigit(ch - '0');
        }
    }
}

static void testChain() {
    Calculator c;
    typeNumber(c, "5");
    c.setOperator(BinaryType::Add);
    typeNumber(c, "3");
    c.setOperator(BinaryType::Multiply);
    CHECK_EQ(c.displayText(), "8");
    CHECK_EQ(c.expressionText(), "5 + 3 " + MUL + " ");
    typeNumber(c, "2");
    c.equals();
    CHECK_EQ(c.displayText(), "16");
    CHECK_EQ(c.expressionText(), "5 + 3 " + MUL + " 2 =");

    Calculator d;
    typeNumber(d, "10");
    d.setOperator(BinaryType::Divide);
    typeNumber(d, "4");
    d.equals();
    CHECK_EQ(d.displayText(), "2.5");

    Calculator e;
    typeNumber(e, "5");
    e.setOperator(BinaryType::Subtract);
    typeNumber(e, "8");
    e.equals();
    CHECK_EQ(e.displayText(), "-3");

    Calculator f;
    typeNumber(f, "0.1");
    f.setOperator(BinaryType::Add);
    typeNumber(f, "0.2");
    f.equals();
    CHECK_EQ(f.displayText(), "0.3");

    Calculator g;  // operator replaced
    typeNumber(g, "5");
    g.setOperator(BinaryType::Add);
    g.setOperator(BinaryType::Multiply);
    typeNumber(g, "3");
    g.equals();
    CHECK_EQ(g.displayText(), "15");

    Calculator h;  // 5 + = -> 10
    typeNumber(h, "5");
    h.setOperator(BinaryType::Add);
    h.equals();
    CHECK_EQ(h.displayText(), "10");

    Calculator i;  // repeated equals
    typeNumber(i, "5");
    i.setOperator(BinaryType::Add);
    typeNumber(i, "3");
    i.equals();
    i.equals();
    CHECK_EQ(i.displayText(), "11");
    i.equals();
    CHECK_EQ(i.displayText(), "14");

    Calculator j;  // new number after equals starts fresh
    typeNumber(j, "5");
    j.setOperator(BinaryType::Add);
    typeNumber(j, "3");
    j.equals();
    typeNumber(j, "2");
    CHECK_EQ(j.displayText(), "2");
    j.setOperator(BinaryType::Add);
    typeNumber(j, "1");
    j.equals();
    CHECK_EQ(j.displayText(), "3");

    Calculator k;  // continue from result with an operator
    typeNumber(k, "6");
    k.setOperator(BinaryType::Multiply);
    typeNumber(k, "7");
    k.equals();
    k.setOperator(BinaryType::Subtract);
    typeNumber(k, "2");
    k.equals();
    CHECK_EQ(k.displayText(), "40");
}

static void testUnary() {
    Calculator c;
    typeNumber(c, "4");
    c.reciprocal();
    CHECK_EQ(c.displayText(), "0.25");
    CHECK_EQ(c.expressionText(), "1/(4)");

    Calculator d;
    typeNumber(d, "7");
    d.square();
    CHECK_EQ(d.displayText(), "49");
    CHECK_EQ(d.expressionText(), "sqr(7)");

    Calculator e;
    typeNumber(e, "144");
    e.squareRoot();
    CHECK_EQ(e.displayText(), "12");

    Calculator f;
    typeNumber(f, "5");
    f.negate();
    CHECK_EQ(f.displayText(), "-5");
    f.negate();
    CHECK_EQ(f.displayText(), "5");

    Calculator g;  // negate keeps typing alive
    typeNumber(g, "5.");
    g.negate();
    typeNumber(g, "3");
    CHECK_EQ(g.displayText(), "-5.3");

    Calculator h;  // negate on zero stays zero
    h.negate();
    CHECK_EQ(h.displayText(), "0");

    Calculator i;  // unary inside an expression
    typeNumber(i, "5");
    i.setOperator(BinaryType::Add);
    typeNumber(i, "9");
    i.squareRoot();
    CHECK_EQ(i.expressionText(), "5 + " + ROOT + "(9)");
    i.equals();
    CHECK_EQ(i.displayText(), "8");

    Calculator j;  // unary result can be chained
    typeNumber(j, "5");
    j.setOperator(BinaryType::Add);
    typeNumber(j, "9");
    j.squareRoot();
    j.setOperator(BinaryType::Multiply);
    CHECK_EQ(j.displayText(), "8");

    Calculator k;  // nested unary
    typeNumber(k, "3");
    k.square();
    k.squareRoot();
    CHECK_EQ(k.displayText(), "3");
    CHECK_EQ(k.expressionText(), ROOT + "(sqr(3))");
}

static void testPercent() {
    Calculator c;
    typeNumber(c, "200");
    c.setOperator(BinaryType::Add);
    typeNumber(c, "10");
    c.percent();
    CHECK_EQ(c.displayText(), "20");
    c.equals();
    CHECK_EQ(c.displayText(), "220");

    Calculator d;
    typeNumber(d, "50");
    d.percent();
    CHECK_EQ(d.displayText(), "0");
}

static void testErrors() {
    Calculator c;
    typeNumber(c, "5");
    c.setOperator(BinaryType::Divide);
    typeNumber(c, "0");
    c.equals();
    CHECK_EQ(c.displayText(), "Cannot divide by zero");
    CHECK_EQ(c.hasError() ? "1" : "0", "1");
    c.setOperator(BinaryType::Add);  // ignored
    CHECK_EQ(c.displayText(), "Cannot divide by zero");
    typeNumber(c, "7");  // a digit recovers
    CHECK_EQ(c.displayText(), "7");
    CHECK_EQ(c.hasError() ? "1" : "0", "0");

    Calculator d;
    d.setOperator(BinaryType::Divide);
    d.inputDigit(0);
    d.equals();
    CHECK_EQ(d.displayText(), "Result is undefined");
    d.clearAll();
    CHECK_EQ(d.displayText(), "0");

    Calculator e;
    e.reciprocal();
    CHECK_EQ(e.displayText(), "Cannot divide by zero");
    e.clearEntry();
    CHECK_EQ(e.displayText(), "0");

    Calculator f;
    typeNumber(f, "4");
    f.negate();
    f.squareRoot();
    CHECK_EQ(f.displayText(), "Invalid input");

    Calculator g;  // error raised in the middle of a chain
    typeNumber(g, "1");
    g.setOperator(BinaryType::Divide);
    typeNumber(g, "0");
    g.setOperator(BinaryType::Add);
    CHECK_EQ(g.displayText(), "Cannot divide by zero");

    Calculator h;  // overflow
    typeNumber(h, "9999999999999999");
    for (int i = 0; i < 6; ++i) {
        h.square();
    }
    CHECK_EQ(h.displayText(), "Overflow");
}

static void testEntry() {
    Calculator c;
    typeNumber(c, "123");
    c.backspace();
    CHECK_EQ(c.displayText(), "12");
    c.backspace();
    c.backspace();
    CHECK_EQ(c.displayText(), "0");
    c.backspace();
    CHECK_EQ(c.displayText(), "0");

    Calculator d;
    typeNumber(d, "00");
    CHECK_EQ(d.displayText(), "0");
    typeNumber(d, "5");
    CHECK_EQ(d.displayText(), "5");

    Calculator e;
    typeNumber(e, ".5");
    CHECK_EQ(e.displayText(), "0.5");
    typeNumber(e, ".");
    typeNumber(e, "2");
    CHECK_EQ(e.displayText(), "0.52");

    Calculator f;
    typeNumber(f, "1234567");
    CHECK_EQ(f.displayText(), "1,234,567");
    f.negate();
    CHECK_EQ(f.displayText(), "-1,234,567");
    Calculator g;
    typeNumber(g, "1234.5");
    CHECK_EQ(g.displayText(), "1,234.5");
    Calculator h;
    typeNumber(h, "999");
    CHECK_EQ(h.displayText(), "999");

    Calculator i;  // 16 digit limit
    typeNumber(i, "123456789012345678901234");
    CHECK_EQ(i.displayText(), "1,234,567,890,123,456");

    Calculator j;  // CE and C
    typeNumber(j, "5");
    j.setOperator(BinaryType::Add);
    typeNumber(j, "3");
    j.clearEntry();
    CHECK_EQ(j.displayText(), "0");
    CHECK_EQ(j.expressionText(), "5 + ");
    typeNumber(j, "4");
    j.equals();
    CHECK_EQ(j.displayText(), "9");
    j.clearAll();
    CHECK_EQ(j.displayText(), "0");
    CHECK_EQ(j.expressionText(), "");

    Calculator k;  // backspace does nothing on a result
    typeNumber(k, "5");
    k.setOperator(BinaryType::Add);
    typeNumber(k, "3");
    k.equals();
    k.backspace();
    CHECK_EQ(k.displayText(), "8");
}

static void testMemory() {
    Calculator c;
    CHECK_EQ(c.hasMemory() ? "1" : "0", "0");
    typeNumber(c, "5");
    c.memoryStore();
    CHECK_EQ(c.hasMemory() ? "1" : "0", "1");
    c.clearAll();
    CHECK_EQ(c.displayText(), "0");
    c.memoryRecall();
    CHECK_EQ(c.displayText(), "5");
    c.memoryAdd();  // memory = 10
    c.clearAll();
    c.memoryRecall();
    CHECK_EQ(c.displayText(), "10");
    typeNumber(c, "3");
    c.memorySubtract();  // memory = 7
    c.memoryRecall();
    CHECK_EQ(c.displayText(), "7");
    CHECK_EQ(c.memoryText(), "7");
    c.memoryClear();
    CHECK_EQ(c.hasMemory() ? "1" : "0", "0");

    Calculator d;  // recalled value works as an operand
    typeNumber(d, "4");
    d.memoryStore();
    typeNumber(d, "6");
    d.setOperator(BinaryType::Multiply);
    d.memoryRecall();
    d.equals();
    CHECK_EQ(d.displayText(), "24");
}

int main() {
    testChain();
    testUnary();
    testPercent();
    testErrors();
    testEntry();
    testMemory();
    std::cout << (g_total - g_failures) << " / " << g_total << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
