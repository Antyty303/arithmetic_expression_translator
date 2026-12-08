#include <gtest/gtest.h>

#include "lexer.h"
#include "parser.h"
#include "postfix_converter.h"
#include "evaluator.h"
#include "errors.h"

#include <cstddef>
#include <exception>
#include <string>
#include <string_view>

using namespace translator;

namespace {
    double evaluate_string(std::string_view input) {
        auto tokens = Lexer::tokenize(input);
        auto resolved = Parser::parse(tokens);
        auto postfix = PostfixConverter::convert(resolved);
        return Evaluator::evaluate(postfix);
    }
}//namespace

namespace {
    struct ValidCase {
        std::string name;
        std::string input;
        double expected;
    };

    class IntegrationValidTest : public ::testing::TestWithParam<ValidCase> {};

    TEST_P(IntegrationValidTest, EvaluatesToExpectedResult) {
        const auto& c = GetParam();
        SCOPED_TRACE("input: \"" + c.input + "\"");
        EXPECT_DOUBLE_EQ(evaluate_string(c.input), c.expected);
    }

    INSTANTIATE_TEST_SUITE_P(
        Expressions,
        IntegrationValidTest,
        ::testing::Values(
            // === Базовая арифметика ===
            ValidCase{ "SimpleAdd",      "1+2",       3.0 },
            ValidCase{ "SimpleSub",      "2-3",      -1.0 },
            ValidCase{ "SimpleMul",      "2*3",       6.0 },
            ValidCase{ "SimpleDiv",      "6/3",       2.0 },

            // === Приоритеты и скобки ===
            ValidCase{ "Priority",       "1+2*3",     7.0 },
            ValidCase{ "Parens",         "(1+2)*3",   9.0 },
            ValidCase{ "NestedParens",   "((1+2)*(3+4))", 21.0 },

            // === Унарные операторы ===
            ValidCase{ "UnaryMinus",     "-2",       -2.0 },
            ValidCase{ "UnaryPlus",      "+5",        5.0 },
            ValidCase{ "UnaryInParens",  "2+(-3)",   -1.0 },
            ValidCase{ "DoubleUnary",    "-(-(-2))", -2.0 },

            // === Левая ассоциативность ===
            ValidCase{ "LeftAssocSub",   "10-2-3",    5.0 },
            ValidCase{ "LeftAssocDiv",   "10/2/5",    1.0 },

            // === Пробелы ===
            ValidCase{ "Spaces",         "  2  +  3  ", 5.0 },

            // === Дроби ===
            ValidCase{ "Fractions",      "12.5+3",   15.5 },
            ValidCase{ "FloatPrecision", "0.1+0.2",   0.3 },
            ValidCase{ "MultiFrac",      "2.5 * 4",  10.0 },

            // === Комбинированные ===
            ValidCase{ "Complex",        "(-4 + 6 - (-2) * 3) - 1", 7.0 },
            ValidCase{ "LongChain",      "1+2-3*2+4+5-6+7+8-9+10",   16.0 },
            ValidCase{ 
                "VeryLong",
                "((999999.99 + 0.000001) * (-12345.6789) - ((0.1 + 0.2) * (3.14159265 - 0.0000001))) / (0.0001 * (1234.5678 + (-0.5))) + ((((10.5 - (-9.5)) / 0.00001) * 100000.00001) - ((0.00000001 * 9999999.99999) + (-0.123456789))) - (12345.6789 / 0.001)",
                99947131628.367828369140625
            }
        ),
        [](const ::testing::TestParamInfo<ValidCase>& info) {
            return info.param.name;
        }
    );
}//namespace

namespace {
    struct ErrorCase {
        std::string name;
        std::string input;
        std::size_t expected_pos;
        std::string expected_substr;
    };

    class IntegrationErrorTest : public ::testing::TestWithParam<ErrorCase> {};

    TEST_P(IntegrationErrorTest, ThrowsCorrectException) {
        const auto& c = GetParam();
        SCOPED_TRACE("input: \"" + c.input + "\"");

        try {
            evaluate_string(c.input);
            FAIL() << "expected TranslatorError, none thrown";
        }
        catch (const TranslatorError& e) {
            EXPECT_EQ(e.position(), c.expected_pos);
            EXPECT_NE(std::string(e.what()).find(c.expected_substr), std::string::npos)
                << "what(): " << e.what();
        }
        catch (const std::exception& e) {
            FAIL() << "wrong exception type: " << e.what();
        }
    }

    INSTANTIATE_TEST_SUITE_P(
        Errors,
        IntegrationErrorTest,
        ::testing::Values(
            // === LexError ===
            ErrorCase{ "LexLoneDot",       ".",         0, "missing integer part." },
            ErrorCase{ "LexMissingFrac",   "1.",        1, "missing fractional part." },
            ErrorCase{ "LexLeadingZero",   "00123",     0, "leading zero." },
            ErrorCase{ "LexInvalidChar",   "2 + $ 3",   4, "invalid character." },

            // === ParseError ===
            ErrorCase{ "ParseEmptyParens", "()",        1, "empty expression inside parentheses." },
            ErrorCase{ "ParseTwoOps",      "2+-3",      2, "operator after operator." },
            ErrorCase{ "ParseNoOperator",  "(2)(3)",    3, "missing operator." },
            ErrorCase{ "ParseUnclosed",    "(2+3",      0, "missing closing parenthesis." },
            ErrorCase{ "ParseInsufficient","2+",        1, "insufficient operands for operator." },

            // === EvalError ===
            ErrorCase{ "EvalDivZero",      "1/0",       1, "division by zero." },
            ErrorCase{ "EvalDivZeroExpr",  "1/(2-2)",   1, "division by zero." },
            ErrorCase{ "EvalEmptyInput",   "",          0, "empty expression." }
        ),
        [](const ::testing::TestParamInfo<ErrorCase>& info) {
            return info.param.name;
        }
    );
}//namespace