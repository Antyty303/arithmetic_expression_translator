#include "parser.h"
#include "errors.h"
#include "operator_registry.h"
#include "token.h"
#include <my/stack.h>
#include <my/vector.h>
#include <memory>
#include <string>

namespace translator{

	namespace {
		enum class ParseState {
			ExprStart, Operand, Operator
	    };
        
        std::unique_ptr<ResolvedOperatorToken> resolve(const OperatorToken& op, std::size_t arity) {
            const auto& reg = OperatorRegistry::instance();
            const auto* profile = reg.find(op.name(), arity);
            if (profile) {
                return std::make_unique<ResolvedOperatorToken>(op.position(), op.name(), profile, arity);
            }
            
            if (!reg.contains(op.name())) {
                throw ParseError(op.position(), "unknown operator '" + op.name() + "'.");
            }
            throw ParseError(op.position(), "operator '" + op.name() + "' doesn't support " + std::to_string(arity) + " operand(s).");
        }
	}

	my::vector<std::unique_ptr<Token>> Parser::parse(const my::vector<std::unique_ptr<Token>>& tokens) {
        my::vector<std::unique_ptr<Token>> resolved_tokens;
        resolved_tokens.reserve(tokens.size());
        my::stack<size_t> paren_stack;
        size_t first_unclosed_pos = 0;
        size_t last_operator_pos = 0;
        ParseState state = ParseState::ExprStart;

        for (const std::unique_ptr<Token>& token : tokens) {
            const NumberToken* num = dynamic_cast<const NumberToken*>(token.get());
            const LParenToken* lp = dynamic_cast<const LParenToken*>(token.get());
            const RParenToken* rp = dynamic_cast<const RParenToken*>(token.get());
            const OperatorToken* op = dynamic_cast<const OperatorToken*>(token.get());

            switch (state) {
            case ParseState::ExprStart:
                if (num) {
                    resolved_tokens.push_back(std::make_unique<NumberToken>(*num));
                    state = ParseState::Operand;
                    break;
                }
                if (op) {
                    last_operator_pos = op->position();
                    resolved_tokens.push_back(resolve(*op, 1));
                    state = ParseState::Operator;
                    break;
                }
                if (lp) {
                    if (paren_stack.empty()) {
                        first_unclosed_pos = lp->position();
                    }
                    paren_stack.push(lp->position());
                    resolved_tokens.push_back(std::make_unique<LParenToken>(*lp));
                    state = ParseState::ExprStart;
                    break;
                }
                if (rp) {
                    if (paren_stack.empty()) {
                        throw ParseError(rp->position(), "missing opening parenthesis.");
                    }
                    throw ParseError(rp->position(), "empty expression inside parentheses.");
                }
                break;

            case ParseState::Operand:
                if (num) {
                    throw ParseError(num->position(), "operand after operand.");
                }
                if (op) {
                    last_operator_pos = op->position();
                    resolved_tokens.push_back(resolve(*op, 2));
                    state = ParseState::Operator;
                    break;
                }
                if (lp) {
                    throw ParseError(lp->position(), "missing operator.");
                }
                if (rp) {
                    if (paren_stack.empty()) {
                        throw ParseError(rp->position(), "missing opening parenthesis.");
                    }
                    paren_stack.pop();
                    resolved_tokens.push_back(std::make_unique<RParenToken>(*rp));
                    state = ParseState::Operand;
                    break;
                }
                break;

            case ParseState::Operator:
                if (num) {
                    resolved_tokens.push_back(std::make_unique<NumberToken>(*num));
                    state = ParseState::Operand;
                    break;
                }
                if (op) {
                    throw ParseError(op->position(), "operator after operator.");
                }
                if (lp) {
                    if (paren_stack.empty()) {
                        first_unclosed_pos = lp->position();
                    }
                    paren_stack.push(lp->position());
                    resolved_tokens.push_back(std::make_unique<LParenToken>(*lp));
                    state = ParseState::ExprStart;
                    break;
                }
                if (rp) {
                    throw ParseError(rp->position(), "insufficient operands for operator.");
                }
                break;
            }
        }
        //EOF
        switch (state) {
        case ParseState::ExprStart:
            if (!paren_stack.empty()) {
                throw ParseError(first_unclosed_pos, "missing closing parenthesis.");
            }
            return resolved_tokens;

        case ParseState::Operand:
            if (!paren_stack.empty()) {
                throw ParseError(first_unclosed_pos, "missing closing parenthesis.");
            }
            return resolved_tokens;

        case ParseState::Operator:
            throw ParseError(last_operator_pos, "insufficient operands for operator.");
        }

        return resolved_tokens;
	}

}