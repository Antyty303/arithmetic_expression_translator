#include <gtest/gtest.h>

#include "lexer.h"
#include "errors.h"
#include "token.h"

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

using namespace translator;

namespace {
    const NumberToken* as_number(const Token* t) { return dynamic_cast<const NumberToken*>(t); }
    const OperatorToken* as_operator(const Token* t) { return dynamic_cast<const OperatorToken*>(t); }
    const LParenToken* as_lparen(const Token* t) { return dynamic_cast<const LParenToken*>(t); }
    const RParenToken* as_rparen(const Token* t) { return dynamic_cast<const RParenToken*>(t); }
    const ConstantToken* as_constant(const Token* t) { return dynamic_cast<const ConstantToken*>(t); }
    const CommaToken* as_comma(const Token* t) { return dynamic_cast<const CommaToken*>(t); }

    void expect_number(const Token* t, std::size_t pos, double value) {
        const auto* n = as_number(t);
        ASSERT_NE(n, nullptr);
        EXPECT_EQ(n->position(), pos);
        EXPECT_DOUBLE_EQ(n->value(), value);
    }

    void expect_operator(const Token* t, std::size_t pos, const std::string& name) {
        const auto* o = as_operator(t);
        ASSERT_NE(o, nullptr);
        EXPECT_EQ(o->position(), pos);
        EXPECT_EQ(o->name(), name);
    }

    void expect_lparen(const Token* t, std::size_t pos) {
        const auto* lp = as_lparen(t);
        ASSERT_NE(lp, nullptr);
        EXPECT_EQ(lp->position(), pos);
    }

    void expect_rparen(const Token* t, std::size_t pos) {
        const auto* rp = as_rparen(t);
        ASSERT_NE(rp, nullptr);
        EXPECT_EQ(rp->position(), pos);
    }

    void expect_constant(const Token* t, std::size_t pos, const std::string& name) {
        const auto* c = as_constant(t);
        ASSERT_NE(c, nullptr);
        EXPECT_EQ(c->position(), pos);
        EXPECT_EQ(c->name(), name);
    }

    void expect_comma(const Token* t, std::size_t pos) {
        const auto* c = as_comma(t);
        ASSERT_NE(c, nullptr);
        EXPECT_EQ(c->position(), pos);
    }

    void expect_lex_error(std::string_view input, std::size_t position, const std::string& substr) {
        try {
            Lexer::tokenize(input);
            FAIL() << "expected LexError for input: \"" << input << "\"";
        }
        catch (const LexError& e) {
            EXPECT_EQ(e.position(), position) << "input: \"" << input << "\"";
            EXPECT_NE(std::string(e.what()).find(substr), std::string::npos)
                << "message was: \"" << e.what() << "\""
                << " (expected substring: \"" << substr << "\")"
                << ", input: \"" << input << "\"";
        }
        catch (const std::exception& e) {
            FAIL() << "unexpected exception type: " << e.what();
        }
    }
}//namespace

TEST(LexerTest, EmptyInput) {
    EXPECT_TRUE(Lexer::tokenize("").empty());
}

TEST(LexerTest, OnlySpaces) {
    EXPECT_TRUE(Lexer::tokenize("   ").empty());
}

TEST(LexerTest, SpacesAndTabs) {
    EXPECT_TRUE(Lexer::tokenize(" \t \t ").empty());
}

TEST(LexerTest, TrailingNewline) {
    auto tokens = Lexer::tokenize("2+3\n");
    ASSERT_EQ(tokens.size(), 3u);
    expect_number(tokens[0].get(), 0, 2.0);
    expect_operator(tokens[1].get(), 1, "+");
    expect_number(tokens[2].get(), 2, 3.0);
}

TEST(LexerTest, SimpleSum) {
    auto tokens = Lexer::tokenize("2+3");
    ASSERT_EQ(tokens.size(), 3u);
    expect_number(tokens[0].get(), 0, 2.0);
    expect_operator(tokens[1].get(), 1, "+");
    expect_number(tokens[2].get(), 2, 3.0);
}

TEST(LexerTest, SpacesAroundOperators) {
    auto tokens = Lexer::tokenize(" 2 + 3 ");
    ASSERT_EQ(tokens.size(), 3u);
    expect_number(tokens[0].get(), 1, 2.0);
    expect_operator(tokens[1].get(), 3, "+");
    expect_number(tokens[2].get(), 5, 3.0);
}

TEST(LexerTest, DecimalFraction) {
    auto tokens = Lexer::tokenize("0.5");
    ASSERT_EQ(tokens.size(), 1u);
    expect_number(tokens[0].get(), 0, 0.5);
}

TEST(LexerTest, TwoDigitFraction) {
    auto tokens = Lexer::tokenize("12.34");
    ASSERT_EQ(tokens.size(), 1u);
    expect_number(tokens[0].get(), 0, 12.34);
}

TEST(LexerTest, Zero) {
    auto tokens = Lexer::tokenize("0");
    ASSERT_EQ(tokens.size(), 1u);
    expect_number(tokens[0].get(), 0, 0.0);
}

TEST(LexerTest, ZeroPointZero) {
    auto tokens = Lexer::tokenize("0.0");
    ASSERT_EQ(tokens.size(), 1u);
    expect_number(tokens[0].get(), 0, 0.0);
}

TEST(LexerTest, TrailingZerosInFraction) {
    auto tokens = Lexer::tokenize("0.12300");
    ASSERT_EQ(tokens.size(), 1u);
    expect_number(tokens[0].get(), 0, 0.123);
}

TEST(LexerTest, LeadingDigitNonZero) {
    auto tokens = Lexer::tokenize("123");
    ASSERT_EQ(tokens.size(), 1u);
    expect_number(tokens[0].get(), 0, 123.0);
}

TEST(LexerTest, Parentheses) {
    auto tokens = Lexer::tokenize("(2)");
    ASSERT_EQ(tokens.size(), 3u);
    expect_lparen(tokens[0].get(), 0);
    expect_number(tokens[1].get(), 1, 2.0);
    expect_rparen(tokens[2].get(), 2);
}

TEST(LexerTest, NestedParentheses) {
    auto tokens = Lexer::tokenize("()()))");
    ASSERT_EQ(tokens.size(), 6u);
    expect_lparen(tokens[0].get(), 0);
    expect_rparen(tokens[1].get(), 1);
    expect_lparen(tokens[2].get(), 2);
    expect_rparen(tokens[3].get(), 3);
    expect_rparen(tokens[4].get(), 4);
    expect_rparen(tokens[5].get(), 5);
}

TEST(LexerTest, AllOperators) {
    auto tokens = Lexer::tokenize("+-*/");
    ASSERT_EQ(tokens.size(), 4u);
    expect_operator(tokens[0].get(), 0, "+");
    expect_operator(tokens[1].get(), 1, "-");
    expect_operator(tokens[2].get(), 2, "*");
    expect_operator(tokens[3].get(), 3, "/");
}

TEST(LexerTest, NumberFollowedByOperator) {
    auto tokens = Lexer::tokenize("12.5+3");
    ASSERT_EQ(tokens.size(), 3u);
    expect_number(tokens[0].get(), 0, 12.5);
    expect_operator(tokens[1].get(), 4, "+");
    expect_number(tokens[2].get(), 5, 3.0);
}

TEST(LexerTest, NumberFollowedByParen) {
    auto tokens = Lexer::tokenize("2(3)");
    ASSERT_EQ(tokens.size(), 4u);
    expect_number(tokens[0].get(), 0, 2.0);
    expect_lparen(tokens[1].get(), 1);
    expect_number(tokens[2].get(), 2, 3.0);
    expect_rparen(tokens[3].get(), 3);
}

TEST(LexerError, NumberOutOfDoubleRange) {
    //from_chars will return out_of_range
    expect_lex_error(
        "99999999999999999999999999999999999999999999999999999999"
        "99999999999999999999999999999999999999999999999999999999"
        "99999999999999999999999999999999999999999999999999999999"
        "99999999999999999999999999999999999999999999999999999999"
        "99999999999999999999999999999999999999999999999999999999"
        "99999999999999999999999999999999999999999999999999999999",
        0, "out of");
}

TEST(LexerTest, PositionsWithLeadingSpaces) {
    auto tokens = Lexer::tokenize("   (  2  +  3)   ");
    ASSERT_EQ(tokens.size(), 5u);
    expect_lparen(tokens[0].get(), 3);
    expect_number(tokens[1].get(), 6, 2.0);
    expect_operator(tokens[2].get(), 9, "+");
    expect_number(tokens[3].get(), 12, 3.0);
    expect_rparen(tokens[4].get(), 13);
}

TEST(LexerTest, SingleConstant) {
    auto tokens = Lexer::tokenize("pi");
    ASSERT_EQ(tokens.size(), 1u);
    expect_constant(tokens[0].get(), 0, "pi");
}

TEST(LexerTest, ConstantWithDigits) {
    auto tokens = Lexer::tokenize("Hi2");
    ASSERT_EQ(tokens.size(), 1u);
    expect_constant(tokens[0].get(), 0, "Hi2");
}

TEST(LexerTest, ConstantInArithmetic) {
    auto tokens = Lexer::tokenize("2*pi");
    ASSERT_EQ(tokens.size(), 3u);
    expect_number(tokens[0].get(), 0, 2.0);
    expect_operator(tokens[1].get(), 1, "*");
    expect_constant(tokens[2].get(), 2, "pi");
}

TEST(LexerTest, TwoConstantsAroundOperator) {
    auto tokens = Lexer::tokenize("pi+e");
    ASSERT_EQ(tokens.size(), 3u);
    expect_constant(tokens[0].get(), 0, "pi");
    expect_operator(tokens[1].get(), 2, "+");
    expect_constant(tokens[2].get(), 3, "e");
}

TEST(LexerTest, FunctionAfterOperator) {
    auto tokens = Lexer::tokenize("2+sin(0)");
    ASSERT_EQ(tokens.size(), 6u);
    expect_number(tokens[0].get(), 0, 2.0);
    expect_operator(tokens[1].get(), 1, "+");
    expect_operator(tokens[2].get(), 2, "sin");
    expect_lparen(tokens[3].get(), 5);
    expect_number(tokens[4].get(), 6, 0.0);
    expect_rparen(tokens[5].get(), 7);
}

TEST(LexerTest, FunctionWithMultipleArgs) {
    auto tokens = Lexer::tokenize("max(1,2)");
    ASSERT_EQ(tokens.size(), 6u);
    expect_operator(tokens[0].get(), 0, "max");
    expect_lparen(tokens[1].get(), 3);
    expect_number(tokens[2].get(), 4, 1.0);
    expect_comma(tokens[3].get(), 5);
    expect_number(tokens[4].get(), 6, 2.0);
    expect_rparen(tokens[5].get(), 7);
}

TEST(LexerTest, FunctionWithConstantArgs) {
    auto tokens = Lexer::tokenize("pow(pi,e)");
    ASSERT_EQ(tokens.size(), 6u);
    expect_operator(tokens[0].get(), 0, "pow");
    expect_lparen(tokens[1].get(), 3);
    expect_constant(tokens[2].get(), 4, "pi");
    expect_comma(tokens[3].get(), 6);
    expect_constant(tokens[4].get(), 7, "e");
    expect_rparen(tokens[5].get(), 8);
}

TEST(LexerTest, LeftShift) {
    auto tokens = Lexer::tokenize("a<<b");
    ASSERT_EQ(tokens.size(), 3u);
    expect_constant(tokens[0].get(), 0, "a");
    expect_operator(tokens[1].get(), 1, "<<");
    expect_constant(tokens[2].get(), 3, "b");
}

TEST(LexerTest, RightShift) {
    auto tokens = Lexer::tokenize("a>>b");
    ASSERT_EQ(tokens.size(), 3u);
    expect_constant(tokens[0].get(), 0, "a");
    expect_operator(tokens[1].get(), 1, ">>");
    expect_constant(tokens[2].get(), 3, "b");
}

TEST(LexerTest, MixedBitwise) {
    auto tokens = Lexer::tokenize("a&b|c^d");
    ASSERT_EQ(tokens.size(), 7u);
    expect_constant(tokens[0].get(), 0, "a");
    expect_operator(tokens[1].get(), 1, "&");
    expect_constant(tokens[2].get(), 2, "b");
    expect_operator(tokens[3].get(), 3, "|");
    expect_constant(tokens[4].get(), 4, "c");
    expect_operator(tokens[5].get(), 5, "^");
    expect_constant(tokens[6].get(), 6, "d");
}

struct LexerErrorCase {
    std::string name;
    std::string input;
    std::size_t expected_pos;
    std::string expected_substr;
};

class LexerErrorTest : public ::testing::TestWithParam<LexerErrorCase> {};

TEST_P(LexerErrorTest, ThrowsWithPositionAndMessage) {
    const LexerErrorCase& c = GetParam();
    SCOPED_TRACE("input: \"" + c.input + "\"");

    try {
        Lexer::tokenize(c.input);
        FAIL() << "expected LexError, none thrown";
    }
    catch (const LexError& e) {
        EXPECT_EQ(e.position(), c.expected_pos);
        EXPECT_NE(std::string(e.what()).find(c.expected_substr), std::string::npos)
            << "what(): " << e.what();
    }
    catch (const std::exception& e) {
        FAIL() << "wrong exception type: " << e.what();
    }
}

INSTANTIATE_TEST_SUITE_P(
    AllErrors,
    LexerErrorTest,
    ::testing::Values(
        LexerErrorCase{ "LoneDot",             ".",         0, "missing integer part." },
        LexerErrorCase{ "DotBeforeDigit",      ".1",        0, "missing integer part." },
        LexerErrorCase{ "DotAfterDigit",       "1.",        1, "missing fractional part." },
        LexerErrorCase{ "TwoDotsInRow",        "1..2",      1, "missing fractional part." },
        LexerErrorCase{ "SecondDot",           "1.2.3",     3, "missing integer part." },
        LexerErrorCase{ "LeadingZero1",        "01",        0, "leading zero." },
        LexerErrorCase{ "LeadingZeroN",        "00123",     0, "leading zero." },
        LexerErrorCase{ "Dollar",              "2 + $ 3",   4, "invalid character." },
        LexerErrorCase{ "LeadingZeroFraction", "00.5",      0, "leading zero." },
        LexerErrorCase{ "GreaterThanInExpr",   "a > b",     2, "Invalid operator '>'" },
        LexerErrorCase{ "LessThanBeforeDigit", "2 < 3",     2, "Invalid operator '<'" }
    ),
    [](const ::testing::TestParamInfo<LexerErrorCase>& info) {
        return info.param.name;
    }
);