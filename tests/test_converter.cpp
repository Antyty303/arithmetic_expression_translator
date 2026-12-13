#include <gtest/gtest.h>

#include "operator_registry.h"
#include "postfix_converter.h"
#include "parser.h"
#include "lexer.h"
#include "token.h"

#include <cstddef>
#include <exception>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>

using namespace translator;

namespace {
    std::string format_number(double v) {
        std::ostringstream oss;
        oss << std::setprecision(15) << v;
        return oss.str();
    }

    //for display only: "+" with arity=1 -> "pos", "-" with arity=1 -> "neg"
    std::string to_rpn(const my::vector<std::unique_ptr<Token>>& postfix) {
        std::string result;
        for (const auto& t : postfix) {
            if (!result.empty()) result += ' ';
            if (const auto* c = dynamic_cast<const ResolvedConstantToken*>(t.get())) {
                result += c->name();
            }
            else if (const auto* n = dynamic_cast<const NumberToken*>(t.get())) {
                result += format_number(n->value());
            }
            else if (const auto* op = dynamic_cast<const ResolvedOperatorToken*>(t.get())) {
                if (op->concrete_arity() == 1) {
                    if (op->name() == "-")      result += "neg";
                    else if (op->name() == "+") result += "pos";
                    else if (op->name() == "~") result += "~";
                    else                        result += op->name() + "_u";
                }
                else {
                    result += op->name();
                }
            }
            else {
                result += "<?>";
            }
        }
        return result;
    }

    std::string convert_string(std::string_view s) {
        auto tokens = Lexer::tokenize(s);
        auto resolved = Parser::parse(tokens);
        auto postfix = PostfixConverter::convert(resolved);
        return to_rpn(postfix);
    }

    const NumberToken* as_number(const Token* t) {
        return dynamic_cast<const NumberToken*>(t);
    }
    const ResolvedOperatorToken* as_resolved(const Token* t) {
        return dynamic_cast<const ResolvedOperatorToken*>(t);
    }
    const LParenToken* as_lparen(const Token* t) {
        return dynamic_cast<const LParenToken*>(t);
    }
    const RParenToken* as_rparen(const Token* t) {
        return dynamic_cast<const RParenToken*>(t);
    }

    void expect_number(const Token* t, std::size_t pos, double value) {
        const auto* n = as_number(t);
        ASSERT_NE(n, nullptr) << "expected NumberToken at pos " << pos;
        EXPECT_EQ(n->position(), pos);
        EXPECT_DOUBLE_EQ(n->value(), value);
    }
    void expect_op(const Token* t, const std::string& name, std::size_t arity, std::size_t pos, int priority) {
        const auto* rop = as_resolved(t);
        ASSERT_NE(rop, nullptr) << "expected ResolvedOperatorToken at pos " << pos;
        EXPECT_EQ(rop->name(), name);
        EXPECT_EQ(rop->concrete_arity(), arity);
        EXPECT_EQ(rop->position(), pos);
        ASSERT_NE(rop->profile(), nullptr);
        EXPECT_EQ(rop->profile()->priority, priority);
    }
}//namespace

struct RpnCase {
    std::string name;
    std::string input;
    std::string expected_rpn;
};

class RpnConversionTest : public ::testing::TestWithParam<RpnCase> {};

TEST_P(RpnConversionTest, ProducesExpectedPostfix) {
    const RpnCase& c = GetParam();
    SCOPED_TRACE("input: \"" + c.input + "\"");
    EXPECT_EQ(convert_string(c.input), c.expected_rpn);
}

INSTANTIATE_TEST_SUITE_P(
    Conversions,
    RpnConversionTest,
    ::testing::Values(
        RpnCase{ "SingleNumber",         "42",           "42" },
        RpnCase{ "SimpleSum",            "2+3",          "2 3 +" },
        RpnCase{ "SimpleSub",            "2-3",          "2 3 -" },
        RpnCase{ "SimpleMul",            "2*3",          "2 3 *" },
        RpnCase{ "SimpleDiv",            "6/3",          "6 3 /" },

        RpnCase{ "MulBeforeAdd",         "2+3*4",        "2 3 4 * +" },
        RpnCase{ "MulBeforeAddR",        "2*3+4",        "2 3 * 4 +" },
        RpnCase{ "DivBeforeSub",         "10-6/2",       "10 6 2 / -" },
        RpnCase{ "MixedPriority",        "1+2*3-4/5",    "1 2 3 * + 4 5 / -" },

        RpnCase{ "LeftAssocSub",         "8-3-2",        "8 3 - 2 -" },
        RpnCase{ "LeftAssocDiv",         "6/3/2",        "6 3 / 2 /" },
        RpnCase{ "LeftAssocPlus",        "2+3+4",        "2 3 + 4 +" },
        RpnCase{ "LeftAssocMixed",       "10-2-3-4",     "10 2 - 3 - 4 -" },

        RpnCase{ "ParenSingle",          "(2)",          "2" },
        RpnCase{ "ParenDouble",          "((2))",        "2" },
        RpnCase{ "ParenAddMul",          "(1+2)*3",      "1 2 + 3 *" },
        RpnCase{ "ParenMulAdd",          "1*(2+3)",      "1 2 3 + *" },
        RpnCase{ "ParenTwoGroups",       "(1+2)*(3+4)",  "1 2 + 3 4 + *" },
        RpnCase{ "ParenDeep",            "((1+2)*(3+4))/2", "1 2 + 3 4 + * 2 /" },

        RpnCase{ "UnaryMinus",           "-2",           "2 neg" },
        RpnCase{ "UnaryPlus",            "+2",           "2 pos" },
        RpnCase{ "UnaryInParen",         "(-2)",         "2 neg" },
        RpnCase{ "UnaryNegNeg",          "-(-2)",        "2 neg neg" },
        RpnCase{ "UnaryHigherThanMul",   "-2/7",         "2 neg 7 /" },
        RpnCase{ "UnaryHigherThanAdd",   "-2+3",         "2 neg 3 +" },
        RpnCase{ "UnaryInExpression",    "2*(-3)+1",     "2 3 neg * 1 +" },
        RpnCase{ "UnaryInParens",        "-2*(-3)",      "2 neg 3 neg *" },
        RpnCase{ "UnaryBigExpression",   "(-4+6-(-2)*3)-1", "4 neg 6 + 2 neg 3 * - 1 -" },

        RpnCase{ "Fraction",             "1.5+2.5",      "1.5 2.5 +" },
        RpnCase{ "FractionMul",          "0.5*0.5",      "0.5 0.5 *" },

        RpnCase{ "Empty",                "",             "" },
        RpnCase{ "SpacesOnly",           "   ",          "" },

        RpnCase{ "SingleConstant",       "pi",             "pi" },
        RpnCase{ "ConstantInMath",       "2*pi",           "2 pi *" },
        RpnCase{ "TwoConstants",         "pi + e",         "pi e +" },
        RpnCase{ "ConstantExpression",   "pi*2 + e/3",     "pi 2 * e 3 / +" },

        RpnCase{ "FunctionUnary",        "sin(0)",         "0 sin_u" },
        RpnCase{ "FunctionBinary",       "max(1, 2)",      "1 2 max" },
        RpnCase{ "FunctionNested",       "sin(cos(0))",    "0 cos_u sin_u" },
        RpnCase{ "FunctionWithMath",     "sin(pi/2)",      "pi 2 / sin_u" },
        RpnCase{ "FunctionInExpr",       "pow(2, 3) + 1",  "2 3 pow 1 +" },
        RpnCase{ "FunctionWithOpArg",    "max(1+2, 3*4)",  "1 2 + 3 4 * max" },
        RpnCase{ "FunctionChained",      "sin(0) * cos(0)","0 sin_u 0 cos_u *" },

        RpnCase{ "PowerOp",              "2**3",           "2 3 **" },
        RpnCase{ "BitwiseNot",           "~5",             "5 ~" },
        RpnCase{ "BitwiseAnd",           "1 & 2",          "1 2 &" },
        RpnCase{ "BitwiseOr",            "1 | 2",          "1 2 |" },
        RpnCase{ "BitwiseXor",           "1 ^ 2",          "1 2 ^" },
        RpnCase{ "LeftShift",            "1 << 8",         "1 8 <<" },
        RpnCase{ "RightShift",           "8 >> 1",         "8 1 >>" },
        RpnCase{ "MixedBitwise",         "1 & 2 | 3",      "1 2 & 3 |" }
    ),
    [](const ::testing::TestParamInfo<RpnCase>& info) {
        return info.param.name;
    }
);

TEST(PostfixConverter, EmptyInput) {
    my::vector<std::unique_ptr<Token>> empty;
    auto r = PostfixConverter::convert(empty);
    EXPECT_TRUE(r.empty());
}

TEST(PostfixConverter, NoParenthesesInOutput) {
    auto tokens = Lexer::tokenize("((1+2))*(3+(4*5))");
    auto resolved = Parser::parse(tokens);
    auto postfix = PostfixConverter::convert(resolved);

    for (const auto& t : postfix) {
        EXPECT_EQ(as_lparen(t.get()), nullptr) << "LParen found in postfix";
        EXPECT_EQ(as_rparen(t.get()), nullptr) << "RParen found in postfix";
    }
}

TEST(PostfixConverter, PreservesPositions) {
    auto postfix = PostfixConverter::convert(
        Parser::parse(Lexer::tokenize("2 + 3 * 4")));
    ASSERT_EQ(postfix.size(), 5u);

    expect_number(postfix[0].get(), 0u, 2.0);
    expect_number(postfix[1].get(), 4u, 3.0);
    expect_number(postfix[2].get(), 8u, 4.0);

    expect_op(postfix[3].get(), "*", 2u, 6u, 2);
    expect_op(postfix[4].get(), "+", 2u, 2u, 1);
}

TEST(PostfixConverter, PreservesUnaryArity) {
    auto postfix = PostfixConverter::convert(
        Parser::parse(Lexer::tokenize("-2")));
    ASSERT_EQ(postfix.size(), 2u);

    expect_op(postfix[1].get(), "-", 1, 0, 4);
}

TEST(PostfixConverter, DoesNotModifyInput) {
    auto resolved = Parser::parse(Lexer::tokenize("2+3"));
    ASSERT_EQ(resolved.size(), 3u);

    auto postfix = PostfixConverter::convert(resolved);

    ASSERT_EQ(resolved.size(), 3u);
    EXPECT_NE(as_number(resolved[0].get()), nullptr);
    EXPECT_NE(as_resolved(resolved[1].get()), nullptr);
    EXPECT_NE(as_number(resolved[2].get()), nullptr);

    EXPECT_NE(resolved[0].get(), postfix[0].get());
    EXPECT_NE(resolved[2].get(), postfix[2].get());
}

TEST(PostfixConverter, DeepEqualsToSimpleExample) {
    auto postfix = PostfixConverter::convert(
        Parser::parse(Lexer::tokenize("2-3")));
    ASSERT_EQ(postfix.size(), 3u);

    const auto* left = as_number(postfix[0].get());
    const auto* right = as_number(postfix[1].get());
    const auto* op = as_resolved(postfix[2].get());

    ASSERT_NE(left, nullptr);
    ASSERT_NE(right, nullptr);
    ASSERT_NE(op, nullptr);

    EXPECT_EQ(left->value(), 2.0);
    EXPECT_EQ(right->value(), 3.0);
    EXPECT_EQ(op->name(), "-");
}

TEST(PostfixConverter, DropsCommasFromOutput) {
    auto tokens = Lexer::tokenize("max(1, 2, 3)");
    auto resolved = Parser::parse(tokens);
    auto postfix = PostfixConverter::convert(resolved);

    // max(1, 2, 3) -> [Num(1), Num(2), Num(3), ResOp("max", 3)]
    ASSERT_EQ(postfix.size(), 4u);

    for (const auto& t : postfix) {
        EXPECT_EQ(dynamic_cast<const CommaToken*>(t.get()), nullptr)
            << "CommaToken should not appear in postfix output";
    }
}

TEST(PostfixConverter, CommaPopsOperatorsInsideArgs) {
    auto postfix = PostfixConverter::convert(
        Parser::parse(Lexer::tokenize("max(1+2, 3)")));

    ASSERT_EQ(postfix.size(), 5u);
    expect_number(postfix[0].get(), 4u, 1.0);
    expect_number(postfix[1].get(), 6u, 2.0);
    expect_op(postfix[2].get(), "+", 2u, 5u, 1);
    expect_number(postfix[3].get(), 9u, 3.0);
    expect_op(postfix[4].get(), "max", 2u, 0u, 5);
}