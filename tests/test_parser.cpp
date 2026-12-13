#include <gtest/gtest.h>

#include "parser.h"
#include "lexer.h"
#include "errors.h"
#include "operator_registry.h"
#include "token.h"

#include <cstddef>
#include <exception>
#include <memory>
#include <string>
#include <string_view>

using namespace translator;

namespace {
    const NumberToken* as_number(const Token* t) {
        return dynamic_cast<const NumberToken*>(t);
    }
    const LParenToken* as_lparen(const Token* t) {
        return dynamic_cast<const LParenToken*>(t);
    }
    const RParenToken* as_rparen(const Token* t) {
        return dynamic_cast<const RParenToken*>(t);
    }
    const CommaToken* as_comma(const Token* t) {
        return dynamic_cast<const CommaToken*>(t);
    }
    const ResolvedOperatorToken* as_resolved(const Token* t) {
        return dynamic_cast<const ResolvedOperatorToken*>(t);
    }
    const ResolvedConstantToken* as_constant(const Token* t) {
        return dynamic_cast<const ResolvedConstantToken*>(t);
    }


    void expect_number(const Token* t, std::size_t pos, double value) {
        const auto* n = as_number(t);
        ASSERT_NE(n, nullptr) << "expected NumberToken at pos " << pos;
        EXPECT_EQ(n->position(), pos);
        EXPECT_DOUBLE_EQ(n->value(), value);
    }

    void expect_resolved_op(const Token* t, const std::string& name, std::size_t arity, std::size_t pos) {
        const auto* rop = as_resolved(t);
        ASSERT_NE(rop, nullptr) << "expected ResolvedOperatorToken at pos " << pos;
        EXPECT_EQ(rop->name(), name);
        EXPECT_EQ(rop->concrete_arity(), arity);
        EXPECT_EQ(rop->position(), pos);
        ASSERT_NE(rop->profile(), nullptr);
        EXPECT_TRUE(rop->profile()->accepts(arity));
    }

    void expect_lparen(const Token* t, std::size_t pos) {
        const auto* lp = as_lparen(t);
        ASSERT_NE(lp, nullptr) << "expected LParenToken at pos " << pos;
        EXPECT_EQ(lp->position(), pos);
    }

    void expect_rparen(const Token* t, std::size_t pos) {
        const auto* rp = as_rparen(t);
        ASSERT_NE(rp, nullptr) << "expected RParenToken at pos " << pos;
        EXPECT_EQ(rp->position(), pos);
    }

    void expect_comma(const Token* t, std::size_t pos) {
        const auto* c = as_comma(t);
        ASSERT_NE(c, nullptr) << "expected CommaToken at pos " << pos;
        EXPECT_EQ(c->position(), pos);
    }

    void expect_constant(const Token* t, std::size_t pos, const std::string& name) {
        const auto* c = as_constant(t);
        ASSERT_NE(c, nullptr) << "expected ResolvedConstantToken at pos " << pos;
        EXPECT_EQ(c->position(), pos);
        EXPECT_EQ(c->name(), name);
    }

    my::vector<std::unique_ptr<Token>> parse_string(std::string_view s) {
        return Parser::parse(Lexer::tokenize(s));
    }
}//namespace

TEST(Parser, SimpleSum) {
    auto r = parse_string("2+3");
    ASSERT_EQ(r.size(), 3u);
    expect_number(r[0].get(), 0, 2.0);
    expect_resolved_op(r[1].get(), "+", 2, 1);
    expect_number(r[2].get(), 2, 3.0);
}

TEST(Parser, UnaryMinus) {
    auto r = parse_string("-2/7");
    ASSERT_EQ(r.size(), 4u);
    expect_resolved_op(r[0].get(), "-", 1, 0);
    expect_number(r[1].get(), 1, 2.0);
    expect_resolved_op(r[2].get(), "/", 2, 2);
    expect_number(r[3].get(), 3, 7.0);
}

TEST(Parser, UnaryPlus) {
    auto r = parse_string("+5");
    ASSERT_EQ(r.size(), 2u);
    expect_resolved_op(r[0].get(), "+", 1, 0);
    expect_number(r[1].get(), 1, 5.0);
}

TEST(Parser, UnaryInParentheses) {
    auto r = parse_string("2+(-3)");
    ASSERT_EQ(r.size(), 6u);
    expect_number(r[0].get(), 0, 2.0);
    expect_resolved_op(r[1].get(), "+", 2, 1);
    expect_lparen(r[2].get(), 2);
    expect_resolved_op(r[3].get(), "-", 1, 3);
    expect_number(r[4].get(), 4, 3.0);
    expect_rparen(r[5].get(), 5);
}

TEST(Parser, ParenthesizedNumber) {
    auto r = parse_string("(2)");
    ASSERT_EQ(r.size(), 3u);
    expect_lparen(r[0].get(), 0);
    expect_number(r[1].get(), 1, 2.0);
    expect_rparen(r[2].get(), 2);
}

TEST(Parser, NestedParentheses) {
    auto r = parse_string("((2+3))");
    ASSERT_EQ(r.size(), 7u);
    expect_lparen(r[0].get(), 0);
    expect_lparen(r[1].get(), 1);
    expect_number(r[2].get(), 2, 2.0);
    expect_resolved_op(r[3].get(), "+", 2, 3);
    expect_number(r[4].get(), 4, 3.0);
    expect_rparen(r[5].get(), 5);
    expect_rparen(r[6].get(), 6);
}

TEST(Parser, MultipleOperators) {
    auto r = parse_string("1+2*3-4/5");
    ASSERT_EQ(r.size(), 9u);
    expect_number(r[0].get(), 0, 1.0);
    expect_resolved_op(r[1].get(), "+", 2, 1);
    expect_number(r[2].get(), 2, 2.0);
    expect_resolved_op(r[3].get(), "*", 2, 3);
    expect_number(r[4].get(), 4, 3.0);
    expect_resolved_op(r[5].get(), "-", 2, 5);
    expect_number(r[6].get(), 6, 4.0);
    expect_resolved_op(r[7].get(), "/", 2, 7);
    expect_number(r[8].get(), 8, 5.0);
}

TEST(Parser, UnaryAndBinaryMinusHaveDistinctProfiles) {
    auto unary = parse_string("-2");
    auto binary = parse_string("2-3");
    ASSERT_EQ(unary.size(), 2u);
    ASSERT_EQ(binary.size(), 3u);

    const auto* neg = as_resolved(unary[0].get());
    const auto* sub = as_resolved(binary[1].get());
    ASSERT_NE(neg, nullptr);
    ASSERT_NE(sub, nullptr);

    EXPECT_NE(neg->profile(), sub->profile());
    EXPECT_GT(neg->profile()->priority, sub->profile()->priority);
    EXPECT_EQ(neg->concrete_arity(), 1u);
    EXPECT_EQ(sub->concrete_arity(), 2u);
}

TEST(Parser, EmptyInputAccepted) {
    auto r = parse_string("");
    EXPECT_TRUE(r.empty());
}

TEST(Parser, WhitespaceOnlyAccepted) {
    auto r = parse_string("    ");
    EXPECT_TRUE(r.empty());
}

TEST(Parser, ExplicitEmptyVector) {
    my::vector<std::unique_ptr<Token>> input;
    auto r = Parser::parse(input);
    EXPECT_TRUE(r.empty());
}

TEST(Parser, DoesNotModifyInput) {
    auto tokens = Lexer::tokenize("2+3");
    ASSERT_EQ(tokens.size(), 3u);

    auto resolved = Parser::parse(tokens);

    ASSERT_EQ(tokens.size(), 3u);
    EXPECT_NE(as_number(tokens[0].get()), nullptr);
    EXPECT_NE(dynamic_cast<const OperatorToken*>(tokens[1].get()), nullptr);
    EXPECT_NE(as_number(tokens[2].get()), nullptr);

     EXPECT_EQ(as_resolved(tokens[1].get()), nullptr);

    ASSERT_EQ(resolved.size(), 3u);
    EXPECT_NE(as_resolved(resolved[1].get()), nullptr);
}

TEST(Parser, SimpleConstant) {
    auto r = parse_string("pi");
    ASSERT_EQ(r.size(), 1u);
    expect_constant(r[0].get(), 0, "pi");
}

TEST(Parser, ExpressionWithMultipleConstants) {
    auto r = parse_string("pi+e");
    ASSERT_EQ(r.size(), 3u);
    expect_constant(r[0].get(), 0, "pi");
    expect_resolved_op(r[1].get(), "+", 2, 2);
    expect_constant(r[2].get(), 3, "e");
}

TEST(Parser, UnaryFunction) {
    auto r = parse_string("sin(0)");
    ASSERT_EQ(r.size(), 4u);
    expect_resolved_op(r[0].get(), "sin", 1, 0);
    expect_lparen(r[1].get(), 3);
    expect_number(r[2].get(), 4, 0.0);
    expect_rparen(r[3].get(), 5);
}

TEST(Parser, n_naryFunction) {
    auto r = parse_string("max(1, 2, 3, 4, 5, 6, 7, 8)");
    ASSERT_EQ(r.size(), 18u);
    expect_resolved_op(r[0].get(), "max", 8, 0);
    expect_lparen(r[1].get(), 3);
    expect_number(r[2].get(), 4, 1.0);
    expect_comma(r[3].get(), 5);
    expect_number(r[4].get(), 7, 2.0);
    expect_rparen(r[17].get(), 26);
}

TEST(Parser, NestedFunctions) {
    auto r = parse_string("sin(cos(0))");
    ASSERT_EQ(r.size(), 7u);
    expect_resolved_op(r[0].get(), "sin", 1, 0);
    expect_lparen(r[1].get(), 3);
    expect_resolved_op(r[2].get(), "cos", 1, 4);
    expect_lparen(r[3].get(), 7);
    expect_number(r[4].get(), 8, 0.0);
    expect_rparen(r[5].get(), 9);
    expect_rparen(r[6].get(), 10);
}

namespace {
    struct ParseErrorCase {
        std::string name;
        std::string input;
        std::size_t expected_pos;
        std::string expected_substr;
    };

    class ParserErrorTest : public ::testing::TestWithParam<ParseErrorCase> {};

    TEST_P(ParserErrorTest, ThrowsWithPositionAndMessage) {
        const auto& c = GetParam();
        SCOPED_TRACE("input: \"" + c.input + "\"");

        try {
            parse_string(c.input);
            FAIL() << "expected ParseError, none thrown";
        }
        catch (const ParseError& e) {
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
        ParserErrorTest,
        ::testing::Values(
            // === Operator after operator ===
            ParseErrorCase{ "TwoOperators",       "2+-3",     2, "operator after operator." },
            ParseErrorCase{ "TwoOperatorsMul",    "5*-3",     2, "operator after operator." },
            ParseErrorCase{ "DoubleUnaryMinus",   "--2",      1, "operator after operator." },
            ParseErrorCase{ "DoubleUnaryPlus",    "++2",      1, "operator after operator." },
            ParseErrorCase{ "PlusMinus",          "+-2",      1, "operator after operator." },

            // === Operand x LParen ===
            ParseErrorCase{ "MissingOperatorParen", "(2)(3)",  3, "missing operator." },
            ParseErrorCase{ "NumberThenParen",      "2(3)",    1, "missing operator." },

            // === Operand x Number ===
            ParseErrorCase{ "TwoNumbers",         "2 3",      2, "operand after operand." },

            // === ExprStart x RParen ===
            ParseErrorCase{ "EmptyParens",        "()",       1, "empty expression inside parentheses." },
            ParseErrorCase{ "LoneCloseParen",     ")",        0, "missing opening parenthesis." },

            // === Operand x RParen ===
            ParseErrorCase{ "ExtraCloseParen",    "2+3)",     3, "missing opening parenthesis." },

            // === Operand  x EOF ===
            // === Operator x EOF ===
            ParseErrorCase{ "TrailingOperator",   "2+",       1, "insufficient operands for operator." },
            ParseErrorCase{ "TrailingBinary",     "2+3*",     3, "insufficient operands for operator." },
            ParseErrorCase{ "LoneUnaryPlus",      "+",        0, "insufficient operands for operator." },
            ParseErrorCase{ "LoneUnaryMinus",     "-",        0, "insufficient operands for operator." },

            // === Operator x RParen ===
            ParseErrorCase{ "ParenWithTrailingOp", "(2+)",     3, "insufficient operands for operator." },

            // === ExprStart x Op ===
            ParseErrorCase{ "LeadingStar",        "*2",       0, "operator '*' doesn't support 1 operand(s)." },
            ParseErrorCase{ "LeadingSlash",       "/2",       0, "operator '/' doesn't support 1 operand(s)." },

            // === Parenthesis ===
            ParseErrorCase{ "UnclosedParen",      "(2+3",     0, "missing closing parenthesis." },
            ParseErrorCase{ "TwoUnclosedParens",  "((2+3",    0, "missing closing parenthesis." },
            ParseErrorCase{ "ParenAfterOperator", "2*(",      2, "missing closing parenthesis." },

            // === Constants errors ===
            ParseErrorCase{ "UnknownConstant",    "abc",      0, "unknown constant 'abc'." },
            ParseErrorCase{ "UnknownConstInExpr", "1+xyz",    2, "unknown constant 'xyz'." },

            // === Function errors ===
            ParseErrorCase{ "FunctionEmptyArgs",    "sin()",  4, "empty expression inside parentheses." },

            // === Comma errors ===
            ParseErrorCase{ "CommaOutsideFunction",  "1, 2",      1, "unexpected comma." },
            ParseErrorCase{ "CommaAtStart",          ",1",        0, "missing operand." },
            ParseErrorCase{ "CommaAfterOperator",    "1+,2",      2, "unexpected comma." },
            ParseErrorCase{ "CommaBeforeRParen",     "f(1,)",     4, "empty expression inside parentheses." },
            ParseErrorCase{ "DoubleComma",           "f(1,,2)",   4, "missing operand." },
            ParseErrorCase{ "CommaOutsideParens",    "(1, 2)",    2, "unexpected comma." }
        ),
        [](const ::testing::TestParamInfo<ParseErrorCase>& info) {
            return info.param.name;
        }
    );
}//namespace

namespace {
    struct OpExpectation {
        std::string name;
        std::size_t arity;
        int         priority;
    };

    struct PriorityCase {
        std::string name;
        std::string input;
        std::vector<OpExpectation> expected_ops;
    };

    class PriorityMatrixTest : public ::testing::TestWithParam<PriorityCase> {};

    TEST_P(PriorityMatrixTest, AllOperatorsHaveCorrectPriority) {
        const auto& c = GetParam();
        SCOPED_TRACE("input: \"" + c.input + "\"");

        auto tokens = parse_string(c.input);

        std::vector<const ResolvedOperatorToken*> found;
        for (const auto& t : tokens) {
            if (const auto* op = as_resolved(t.get())) {
                found.push_back(op);
            }
        }

        ASSERT_EQ(found.size(), c.expected_ops.size())
            << "operator count mismatch";

        for (std::size_t i = 0; i < found.size(); ++i) {
            SCOPED_TRACE("operator #" + std::to_string(i)
                + " at pos " + std::to_string(found[i]->position()));
            EXPECT_EQ(found[i]->name(), c.expected_ops[i].name);
            EXPECT_EQ(found[i]->concrete_arity(), c.expected_ops[i].arity);
            ASSERT_NE(found[i]->profile(), nullptr);
            EXPECT_EQ(found[i]->profile()->priority, c.expected_ops[i].priority);
        }
    }

    INSTANTIATE_TEST_SUITE_P(
        Expressions,
        PriorityMatrixTest,
        ::testing::Values(
            PriorityCase{
                "SingleUnaryMinus",
                "-2",
                {{"-", 1, 4}}
            },
            PriorityCase{
                "SingleUnaryPlus",
                "+2",
                {{"+", 1, 4}}
            },
            PriorityCase{
                "SingleBinaryAdd",
                "2+3",
                {{"+", 2, 1}}
            },
            PriorityCase{
                "SingleBinaryMul",
                "2*3",
                {{"*", 2, 2}}
            },

            PriorityCase{
                "MixedPrecedence",
                "1+2*3-4/5",
                {{"+", 2, 1}, {"*", 2, 2}, {"-", 2, 1}, {"/", 2, 2}}
            },
            PriorityCase{
                "MulChainAndAddChain",
                "2*3*4+5*6*7",
                {{"*", 2, 2}, {"*", 2, 2}, {"+", 2, 1}, {"*", 2, 2}, {"*", 2, 2}}
            },
            PriorityCase{
                "SubAndDiv",
                "10-6/2-4/2",
                {{"-", 2, 1}, {"/", 2, 2}, {"-", 2, 1}, {"/", 2, 2}}
            },

            PriorityCase{
                "UnaryThenMul",
                "-2*3+4/5",
                {{"-", 1, 4}, {"*", 2, 2}, {"+", 2, 1}, {"/", 2, 2}}
            },
            PriorityCase{
                "UnaryInParens",
                "2*(-3)+4",
                {{"*", 2, 2}, {"-", 1, 4}, {"+", 2, 1}}
            },
            PriorityCase{
                "DoubleUnary",
                "-(-2)+3",
                {{"-", 1, 4}, {"-", 1, 4}, {"+", 2, 1}}
            },
            PriorityCase{
                "UnaryInsideParensThenBinary",
                "(-4+6-(-2)*3)-1",
                {{"-", 1, 4}, {"+", 2, 1}, {"-", 2, 1},
                 {"-", 1, 4}, {"*", 2, 2}, {"-", 2, 1}}
            },

            PriorityCase{
                "LeftAssocSubChain",
                "1-2-3-4",
                {{"-", 2, 1}, {"-", 2, 1}, {"-", 2, 1}}
            },
            PriorityCase{
                "LeftAssocDivChain",
                "6/3/2/1",
                {{"/", 2, 2}, {"/", 2, 2}, {"/", 2, 2}}
            },

            PriorityCase{
                "ParenOverridesPrecedence",
                "(1+2)*(3+4)-5",
                {{"+", 2, 1}, {"*", 2, 2} , {"+", 2, 1}, {"-", 2, 1}}
            },
            PriorityCase{
                "ParenAroundDivision",
                "((1+2)*(3+4))/(5-6)",
                {{"+", 2, 1}, {"*", 2, 2}, {"+", 2, 1}, {"/", 2, 2}, {"-", 2, 1}}
            },
            PriorityCase{
                "NestedGroups",
                "2*(3+(4-5)*6)/7",
                {{"*", 2, 2}, {"+", 2, 1}, {"-", 2, 1}, {"*", 2, 2}, {"/", 2, 2}}
            },

            PriorityCase{
                "FullMix",
                "-1.5+2*(-3.5)/4-(-5)",
                {{"-", 1, 4}, {"+", 2, 1}, {"*", 2, 2},
                 {"-", 1, 4}, {"/", 2, 2}, {"-", 2, 1}, {"-", 1, 4}}
            },

            PriorityCase{
                "FunctionVsBinary",
                "sin(0)+2",
                {{"sin", 1, 5}, {"+", 2, 1}}
            },
            PriorityCase{
                "FunctionInsideBinary",
                "2*sin(0)",
                {{"*", 2, 2}, {"sin", 1, 5}}
            }
        ),
        [](const ::testing::TestParamInfo<PriorityCase>& info) {
            return info.param.name;
        }
    );
}//namespace