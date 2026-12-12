#include <gtest/gtest.h>
#include <vector>
#include <string>
#include "Translator.h"

//полный цикл (Строка -> Токены -> ОПЗ -> Результат)
double calc(const std::string& expr) {
    TQueue<Token> tokens = ArithmeticTranslator::tokenize(expr);
    TQueue<Token> rpn = ArithmeticTranslator::toRPN(tokens);
    return ArithmeticTranslator::evaluate(rpn);
}

//получение строкового представления ОПЗ для проверки порядка токенов
std::vector<std::string> getRPNStrings(const std::string& expr) {
    TQueue<Token> tokens = ArithmeticTranslator::tokenize(expr);
    TQueue<Token> rpn = ArithmeticTranslator::toRPN(tokens);
    std::vector<std::string> result;
    while (!rpn.IsEmpty()) {
        result.push_back(rpn.pop().toString());
    }
    return result;
}

//Лексические тесты
TEST(LexerTest, SingleNumberAndDecimal) {
    auto t1 = ArithmeticTranslator::tokenize("42");
    ASSERT_EQ(t1.GetSize(), 1);
    EXPECT_DOUBLE_EQ(t1.front().value, 42.0);

    auto t2 = ArithmeticTranslator::tokenize("0.00125");
    ASSERT_EQ(t2.GetSize(), 1);
    EXPECT_DOUBLE_EQ(t2.front().value, 0.00125);
}

TEST(LexerTest, WhitespaceHandling) {
    EXPECT_DOUBLE_EQ(calc("  \t\n  12.5   +   (  3.5 *   2 ) \t "), 19.5);
}

TEST(LexerTest, SpaceInsideNumberIsSyntaxError) {
    EXPECT_THROW(calc("12 34"), std::runtime_error);
    EXPECT_THROW(calc("12. 34"), std::runtime_error);
}
TEST(LexerTest, TrailingAndLeadingDots) {
    EXPECT_THROW(ArithmeticTranslator::tokenize("12."), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("12. + 5"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("(12.)"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize(".5"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("2 + .5"), std::runtime_error);
}

TEST(LexerTest, MultipleDotsInNumber) {
    EXPECT_THROW(ArithmeticTranslator::tokenize("12.34.56"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("1..2"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("0.0.0"), std::runtime_error);
}

TEST(LexerTest, ForbiddenAlphabetCharacters) {
    EXPECT_THROW(ArithmeticTranslator::tokenize("2 + x"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("3,14 + 2"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("10 % 3"), std::runtime_error);
    EXPECT_THROW(ArithmeticTranslator::tokenize("[2 + 3]"), std::runtime_error);
}

//Синтаксические тесты
TEST(ParserTest, EmptyAndWhitespaceOnly) {
    EXPECT_THROW(calc(""), std::runtime_error);
    EXPECT_THROW(calc("     \t  "), std::runtime_error);
}

TEST(ParserTest, EmptyParentheses) {
    EXPECT_THROW(calc("()"), std::runtime_error);
    EXPECT_THROW(calc("2 + () * 3"), std::runtime_error);
    EXPECT_THROW(calc("(( ))"), std::runtime_error);
}

TEST(ParserTest, UnbalancedParentheses) {
    EXPECT_THROW(calc("(2 + 3"), std::runtime_error);
    EXPECT_THROW(calc("((2 + 3) * 4"), std::runtime_error);
    EXPECT_THROW(calc("2 + 3)"), std::runtime_error);
    EXPECT_THROW(calc("(2 + 3))"), std::runtime_error);
    EXPECT_THROW(calc(")(2 + 3)("), std::runtime_error);
}

TEST(ParserTest, ImplicitMultiplicationForbidden) {
    EXPECT_THROW(calc("2(3 + 4)"), std::runtime_error);
    EXPECT_THROW(calc("(2 + 3)(4 + 5)"), std::runtime_error);
    EXPECT_THROW(calc("(2 + 3)4"), std::runtime_error);
}

TEST(ParserTest, ConsecutiveBinaryOperators) {
    EXPECT_THROW(calc("2 + * 3"), std::runtime_error);
    EXPECT_THROW(calc("2 / / 3"), std::runtime_error);
    EXPECT_THROW(calc("2 ^ * 3"), std::runtime_error);
    EXPECT_THROW(calc("* 5 + 2"), std::runtime_error);
    EXPECT_THROW(calc("/ 5"), std::runtime_error);
    EXPECT_THROW(calc("^ 5"), std::runtime_error);
}

TEST(ParserTest, TrailingOperators) {
    EXPECT_THROW(calc("2 +"), std::runtime_error);
    EXPECT_THROW(calc("2 + 3 *"), std::runtime_error);
    EXPECT_THROW(calc("2 + -"), std::runtime_error);
    EXPECT_THROW(calc("(2 + 3 -)"), std::runtime_error);
}

//унарные опреции и степень
TEST(TrickyCasesTest, UnaryChains) {

    EXPECT_DOUBLE_EQ(calc("-5"), -5.0);
    EXPECT_DOUBLE_EQ(calc("+5"), 5.0);
    EXPECT_DOUBLE_EQ(calc("--5"), 5.0);
    EXPECT_DOUBLE_EQ(calc("---5"), -5.0);
    EXPECT_DOUBLE_EQ(calc("+-+5"), -5.0);
    EXPECT_DOUBLE_EQ(calc("-+-5"), 5.0);
    EXPECT_DOUBLE_EQ(calc("10 - -5"), 15.0);
    EXPECT_DOUBLE_EQ(calc("10 + -5"), 5.0);
    EXPECT_DOUBLE_EQ(calc("10 * -+2"), -20.0);
}

TEST(TrickyCasesTest, UnaryWithParentheses) {
    EXPECT_DOUBLE_EQ(calc("-(2 + 3)"), -5.0);
    EXPECT_DOUBLE_EQ(calc("+(2 + 3)"), 5.0);
    EXPECT_DOUBLE_EQ(calc("-(-(2 + 3))"), 5.0);
    EXPECT_DOUBLE_EQ(calc("-(2 - 5) * -(3 - 1)"), -6.0);
}

TEST(TrickyCasesTest, PowerAndUnaryPrecedence) {
    EXPECT_DOUBLE_EQ(calc("-2 ^ 2"), -4.0);
    EXPECT_DOUBLE_EQ(calc("(-2) ^ 2"), 4.0);
    EXPECT_DOUBLE_EQ(calc("-2 ^ 3"), -8.0);

    EXPECT_DOUBLE_EQ(calc("2 ^ -2"), 0.25);
    EXPECT_DOUBLE_EQ(calc("2 ^ -3"), 0.125);
    EXPECT_DOUBLE_EQ(calc("-2 ^ -2"), -0.25);
    EXPECT_DOUBLE_EQ(calc("(-2) ^ -2"), 0.25);
}

TEST(TrickyCasesTest, RightAssociativityOfPower) {
    // 2 ^ 3 ^ 2 = 2 ^ (3 ^ 2) = 2 ^ 9 = 512
    EXPECT_DOUBLE_EQ(calc("2 ^ 3 ^ 2"), 512.0);
    // 2 ^ 2 ^ 3 = 2 ^ (2 ^ 3) = 2 ^ 8 = 256 
    EXPECT_DOUBLE_EQ(calc("2 ^ 2 ^ 3"), 256.0);
    // С унарным минусом в показателе: 2 ^ -3 ^ 2 = 2 ^ (-(3^2)) = 2 ^ -9
    EXPECT_DOUBLE_EQ(calc("2 ^ -3 ^ 2"), std::pow(2.0, -9.0));
}

TEST(TrickyCasesTest, LeftAssociativityOfSubAndDiv) {
    EXPECT_DOUBLE_EQ(calc("20 - 5 - 3"), 12.0);
    EXPECT_DOUBLE_EQ(calc("100 / 10 / 2"), 5.0);
    EXPECT_DOUBLE_EQ(calc("12 / 3 * 2"), 8.0);
}

//Проверка порядка токенов в ОПЗ
TEST(RPNOrderTest, CheckExactRPNTokens) {
    std::vector<std::string> expected = { "3", "2", "u-", "*", "5", "+" };
    EXPECT_EQ(getRPNStrings("3 * -2 + 5"), expected);
}

TEST(EvaluatorTest, ComplexExpressionsAndDeepNesting) {
    EXPECT_DOUBLE_EQ(calc("34 + (2 + 12.345 * (3 - 3))"), 36.0);
    EXPECT_DOUBLE_EQ(calc("((((((10))))))"), 10.0);
    EXPECT_DOUBLE_EQ(calc("((2 + 3) * (4 - 1)) ^ 2 / 5 - -10"), 55.0);
    EXPECT_DOUBLE_EQ(calc("16 ^ 0.5 + 27 ^ (1 / 3)"), 7.0);
    EXPECT_DOUBLE_EQ(calc("0 * (123.45 + 678.9)"), 0.0);
    EXPECT_DOUBLE_EQ(calc("0 ^ 5"), 0.0);
    EXPECT_DOUBLE_EQ(calc("5 ^ 0"), 1.0);
    EXPECT_DOUBLE_EQ(calc("0 ^ 0"), 1.0);
}

TEST(EvaluatorTest, LongExpressionStressTest) {
    std::string longExpr = "1";
    for (int i = 0; i < 100; ++i) {
        longExpr += " + 1";
    }
    EXPECT_DOUBLE_EQ(calc(longExpr), 101.0);
}

//Математические ошибки
TEST(MathErrorTest, DivisionByZero) {
    EXPECT_THROW(calc("10 / 0"), std::runtime_error);
    EXPECT_THROW(calc("10 / (5 - 5)"), std::runtime_error);
    EXPECT_THROW(calc("10 / (2 * 3 - 6)"), std::runtime_error);
    EXPECT_THROW(calc("1 / (0 ^ 5)"), std::runtime_error);
}

TEST(MathErrorTest, InvalidPowerOperations) {
    EXPECT_THROW(calc("(-4) ^ 0.5"), std::runtime_error);
    EXPECT_THROW(calc("(-9) ^ (1 / 2)"), std::runtime_error);
}
