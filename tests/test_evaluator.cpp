#include <gtest/gtest.h>

#include "evaluator.h"
#include "postfix_converter.h"
#include "parser.h"
#include "lexer.h"
#include "errors.h"
#include "operator_registry.h"
#include "token.h"

#include <cmath> 
#include <cstddef>
#include <exception>
#include <memory>
#include <string>
#include <string_view>

using namespace translator;

namespace {
    double evaluate_string(std::string_view s) {
        auto tokens = Lexer::tokenize(s);
        auto resolved = Parser::parse(tokens);
        auto postfix = PostfixConverter::convert(resolved);
        return Evaluator::evaluate(postfix);
    }

}//namespace

namespace {
    struct EvalCase {
        std::string name;
        std::string input;
        double expected;
    };

    class EvaluatorValueTest : public ::testing::TestWithParam<EvalCase> {};

    TEST_P(EvaluatorValueTest, ComputesCorrectValue) {
        const auto& c = GetParam();
        SCOPED_TRACE("input: \"" + c.input + "\"");
        EXPECT_DOUBLE_EQ(evaluate_string(c.input), c.expected);
    }

    INSTANTIATE_TEST_SUITE_P(
        Values,
        EvaluatorValueTest,
        ::testing::Values(
            EvalCase{ "SingleInt",     "42",   42.0 },
            EvalCase{ "SingleFrac",    "1.5",   1.5 },
            EvalCase{ "Zero",          "0",     0.0 },
            EvalCase{ "ZeroPointZero", "0.0",   0.0 },

            EvalCase{ "Add",           "2+3",   5.0 },
            EvalCase{ "SubOrder",      "2-3",  -1.0 },
            EvalCase{ "Mul",           "2*3",   6.0 },
            EvalCase{ "DivOrder",      "2/3",   2.0 / 3.0 },
            EvalCase{ "SubNegative",   "3-5",  -2.0 },

            EvalCase{ "MulBeforeAdd",  "2+3*4", 14.0 },
            EvalCase{ "MulBeforeAddR", "2*3+4", 10.0 },
            EvalCase{ "MixedPrio",     "1+2*3-4/5", 1.0 + 6.0 - 0.8 },

            EvalCase{ "LeftSub",  "8-3-2",  3.0 },
            EvalCase{ "LeftDiv",  "6/3/2",  1.0 },
            EvalCase{ "ChainAdd", "1+2+3+4+5", 15.0 },

            EvalCase{ "UnaryMinus",     "-2",         -2.0 },
            EvalCase{ "UnaryPlus",      "+2",          2.0 },
            EvalCase{ "DoubleUnary",    "-(-2)",       2.0 },
            EvalCase{ "UnaryThenMul",   "-2*3",       -6.0 },
            EvalCase{ "UnaryInParen",   "2*(-3)",     -6.0 },
            EvalCase{ "UnaryDiv",       "-2/7",       -2.0 / 7.0 },
            EvalCase{ "UnaryDivNeg",    "-2/(-7)",     2.0 / 7.0 },

            EvalCase{ "ParenSingle",   "(2)",           2.0 },
            EvalCase{ "ParenMul",      "(1+2)*3",       9.0 },
            EvalCase{ "ParenDeep",     "((2+3))",       5.0 },
            EvalCase{ "ParenPriority", "(1+2)*(3+4)",  21.0 },

            EvalCase{ "FullMix", "(-4+6-(-2)*3)-1", 7.0 },

            EvalCase{ "FracAdd",       "1.5+2.5",   4.0 },
            EvalCase{ "FracMul",       "0.5*0.5",   0.25 },
            EvalCase{ "FracHalf",      "1/2",       0.5 },
            EvalCase{ "FracPrecision", "0.1+0.2",   0.3 },

            EvalCase{ "ConstantE",           "e",           2.7182818284590451 },
            EvalCase{ "TwoConstants",        "pi + e",      3.1415926535897932 + 2.7182818284590451 },
            EvalCase{ "ConstantExpression",  "pi/2",        3.1415926535897932 / 2.0 },

            EvalCase{ "FuncSinZero",         "sin(0)",      std::sin(0.0) },
            EvalCase{ "FuncCosZero",         "cos(0)",      std::cos(0.0) },
            EvalCase{ "FuncSqrt",            "sqrt(8)",     std::sqrt(8.0) },
            EvalCase{ "FuncPow",             "pow(2, 3)",   std::pow(2.0, 3.0) },
            EvalCase{ "FuncMax",             "max(5, 2)",   5.0 },
            EvalCase{ "FuncMin",             "min(5, 2)",   2.0 },

            EvalCase{ "FuncNested",          "sin(cos(0.1))", std::sin(std::cos(0.1)) },
            EvalCase{ "FuncComplexArg",      "pow(2+1, 2)", std::pow(3.0, 2.0) },

            EvalCase{ "PowerZero",           "5**0",        1.0 },
            EvalCase{ "PowerFraction",       "4**0.5",      2.0 },
            EvalCase{ "PowerRightAssoc",     "2**3**2",     512.0 },
            EvalCase{ "PowerWithUnary",      "2**(-2)",     0.25 },

            EvalCase{ "BitwiseNot",          "~5",          static_cast<double>(~5LL) },
            EvalCase{ "BitwiseAnd",          "5 & 3",       1.0 },
            EvalCase{ "BitwiseOr",           "5 | 3",       7.0 },
            EvalCase{ "BitwiseXor",          "5 ^ 3",       6.0 },
            EvalCase{ "ShiftLeft",           "1 << 3",      8.0 },
            EvalCase{ "ShiftRight",          "8 >> 2",      2.0 },
            EvalCase{ "BitwiseMixed",        "1 | 2 & 3",   3.0 },
            EvalCase{ "BitwiseWithMath",     "10 - (2 << 1)", 6.0 }
        ),
        [](const ::testing::TestParamInfo<EvalCase>& info) {
            return info.param.name;
        }
    );

}//namespace

namespace {
    struct EvalErrorCase {
        std::string name;
        std::string input;
        std::size_t expected_pos;
        std::string expected_substr;
    };

    class EvaluatorErrorTest : public ::testing::TestWithParam<EvalErrorCase> {};

    TEST_P(EvaluatorErrorTest, ThrowsWithPositionAndMessage) {
        const auto& c = GetParam();
        SCOPED_TRACE("input: \"" + c.input + "\"");

        try {
            evaluate_string(c.input);
            FAIL() << "expected EvalError, none thrown";
        }
        catch (const EvalError& e) {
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
        EvaluatorErrorTest,
        ::testing::Values(
            EvalErrorCase{ "EmptyInput",     "",     0, "empty expression." },
            EvalErrorCase{ "WhitespaceOnly", "   ",  0, "empty expression." },

            EvalErrorCase{ "DivZero",           "1/0",           1, "division by zero." },
            EvalErrorCase{ "ZeroDivZero",       "0/0",           1, "division by zero." },
            EvalErrorCase{ "DivZeroFraction",   "1/0.0",         1, "division by zero." },
            EvalErrorCase{ "DivZeroExpr",       "1/(2-2)",       1, "division by zero." },
            EvalErrorCase{ "DivZeroExprLong",   "5/(3-2-1)",     1, "division by zero." },
            EvalErrorCase{ "DivZeroAfterAdd",   "1+2/(1-1)",     3, "division by zero." },
            EvalErrorCase{ "DivZeroChainFirst", "10/0/2",        2, "division by zero." },
            EvalErrorCase{ "DivZeroInFunc",  "max(1/0, 2)",    5, "division by zero." }
        ),
        [](const ::testing::TestParamInfo<EvalErrorCase>& info) {
            return info.param.name;
        }
    );

}//namespace

TEST(Evaluator, DoesNotModifyInput) {
    auto postfix = PostfixConverter::convert(
        Parser::parse(Lexer::tokenize("2+3")));
    ASSERT_EQ(postfix.size(), 3u);

    const Token* before0 = postfix[0].get();
    const Token* before1 = postfix[1].get();
    const Token* before2 = postfix[2].get();

    Evaluator::evaluate(postfix);

    ASSERT_EQ(postfix.size(), 3u);
    EXPECT_EQ(postfix[0].get(), before0);
    EXPECT_EQ(postfix[1].get(), before1);
    EXPECT_EQ(postfix[2].get(), before2);
}

TEST(Evaluator, EvaluatesManualPostfixOrder) {
    my::vector<std::unique_ptr<Token>> postfix;
    postfix.push_back(std::make_unique<NumberToken>(0, 2.0));
    postfix.push_back(std::make_unique<NumberToken>(1, 3.0));

    const auto* minus = OperatorRegistry::instance().find("-", 2);
    ASSERT_NE(minus, nullptr);

    postfix.push_back(std::make_unique<ResolvedOperatorToken>(
        2, "-", minus, 2));

    EXPECT_DOUBLE_EQ(Evaluator::evaluate(postfix), -1.0);
}

TEST(Evaluator, EmptyPostfixThrows) {
    my::vector<std::unique_ptr<Token>> empty;
    try {
        Evaluator::evaluate(empty);
        FAIL() << "expected EvalError";
    }
    catch (const EvalError& e) {
        EXPECT_EQ(e.position(), 0u);
        EXPECT_NE(std::string(e.what()).find("empty expression"), std::string::npos);
    }
}