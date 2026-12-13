#include "parser.h"
#include "errors.h"
#include "operator_registry.h"
#include "constant_registry.h"
#include "token.h"
#include <my/stack.h>
#include <my/vector.h>
#include <memory>
#include <string>

namespace translator{

	namespace {
		enum class ParseState {
			ExprStart, Operand, Operator, Function
	    };

        struct ParenContext {
            bool is_function = false;
            std::string func_name;
            size_t position = 0;
            size_t arg_count = 0;
        };

        bool is_alphabetic(const std::string& name) {
            return (!name.empty() && (name[0] >= 'a' && name[0] <= 'z' || name[0] >= 'A' && name[0] <= 'Z' || name[0] == '_'));
        }
        
        std::unique_ptr<ResolvedOperatorToken> resolve_op(const OperatorToken& op, std::size_t arity) {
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

        std::unique_ptr<ResolvedConstantToken> resolve_cnst(const ConstantToken& cnst) {
            const auto& reg = ConstantRegistry::instance();
            const auto* profile = reg.find(cnst.name());
            if (profile) {
                return std::make_unique<ResolvedConstantToken>(cnst.position(), cnst.name(), profile->value);
            }
            throw ParseError(cnst.position(), "unknown constant '" + cnst.name() + "'.");
        }
	}

	my::vector<std::unique_ptr<Token>> Parser::parse(const my::vector<std::unique_ptr<Token>>& tokens) {
        my::vector<std::unique_ptr<Token>> resolved_tokens;
        resolved_tokens.reserve(tokens.size());
        my::stack<ParenContext> paren_stack;
        size_t first_unclosed_pos = 0;
        size_t last_operator_pos = 0;
        ParseState state = ParseState::ExprStart;

        const OperatorToken* pending_func = nullptr;
        my::stack<size_t> pending_funcs_token_pos;

        for (const std::unique_ptr<Token>& token : tokens) {
            const NumberToken* num = dynamic_cast<const NumberToken*>(token.get());
            const ConstantToken* cnst = dynamic_cast<const ConstantToken*>(token.get());
            const LParenToken* lp = dynamic_cast<const LParenToken*>(token.get());
            const RParenToken* rp = dynamic_cast<const RParenToken*>(token.get());
            const CommaToken* comma = dynamic_cast<const CommaToken*>(token.get());
            const OperatorToken* op = dynamic_cast<const OperatorToken*>(token.get());

            switch (state) {
            case ParseState::ExprStart:
                if (num) {
                    resolved_tokens.push_back(std::make_unique<NumberToken>(*num));
                    if (!paren_stack.empty() && paren_stack.top().is_function) {
                        paren_stack.top().arg_count++;
                    }
                    state = ParseState::Operand;
                    break;
                }
                if (cnst) {
                    resolved_tokens.push_back(resolve_cnst(*cnst));
                    if (!paren_stack.empty() && paren_stack.top().is_function) {
                        paren_stack.top().arg_count++;
                    }
                    state = ParseState::Operand;
                    break;
                }
                if (op) {
                    last_operator_pos = op->position();
                    if (!paren_stack.empty() && paren_stack.top().is_function) {
                        paren_stack.top().arg_count++;
                    }

                    if (is_alphabetic(op->name())) {
                        pending_func = op;
                        state = ParseState::Function;
                    }
                    else {
                        resolved_tokens.push_back(resolve_op(*op, 1));
                        state = ParseState::Operator;
                    }
                    break;
                }
                if (lp) {
                    if (paren_stack.empty()) {
                        first_unclosed_pos = lp->position();
                    }
                    if (!paren_stack.empty() && paren_stack.top().is_function) {
                        paren_stack.top().arg_count++;
                    }
                    paren_stack.push({ false, "", lp->position(), 0 });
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
                if (comma) {
                    throw ParseError(token->position(), "missing operand.");
                }
                break;

            case ParseState::Operand:
                if (num) {
                    throw ParseError(num->position(), "operand after operand.");
                }
                if (cnst) {
                    throw ParseError(cnst->position(), "operand after operand.");
                }
                if (op) {
                    last_operator_pos = op->position();
                    
                    if (is_alphabetic(op->name())) {
                        throw ParseError(op->position(), "missing operator.");
                    }
                    else {
                        resolved_tokens.push_back(resolve_op(*op, 2));
                        state = ParseState::Operator;
                        break;
                    }
                }
                if (lp) {
                    throw ParseError(lp->position(), "missing operator.");
                }
                if (rp) {
                    if (paren_stack.empty()) {
                        throw ParseError(rp->position(), "missing opening parenthesis.");
                    }
                    ParenContext context = paren_stack.top();
                    paren_stack.pop();

                    if (context.is_function) {
                        resolved_tokens.insert(resolved_tokens.begin() + pending_funcs_token_pos.top(), 
                            resolve_op(OperatorToken(context.position, context.func_name), context.arg_count));
                        pending_funcs_token_pos.pop();
                    }
                    resolved_tokens.push_back(std::make_unique<RParenToken>(*rp));

                    state = ParseState::Operand;
                    break;
                }
                if (comma) {
                    if (paren_stack.empty() || !paren_stack.top().is_function)
                        throw ParseError(comma->position(), "unexpected comma.");
                    resolved_tokens.push_back(std::make_unique<CommaToken>(*comma));
                    state = ParseState::ExprStart;
                    break;
                }
                break;

            case ParseState::Operator:
                if (num) {
                    resolved_tokens.push_back(std::make_unique<NumberToken>(*num));
                    state = ParseState::Operand;
                    break;
                }
                if (cnst) {
                    resolved_tokens.push_back(resolve_cnst(*cnst));
                    state = ParseState::Operand;
                    break;
                }
                if (op) {
                    if (is_alphabetic(op->name())) {
                        pending_func = op;
                        state = ParseState::Function;
                        break;
                    }
                    else throw ParseError(op->position(), "operator after operator.");
                }
                if (lp) {
                    if (paren_stack.empty()) {
                        first_unclosed_pos = lp->position();
                    }
                    paren_stack.push({ false, "", lp->position(), 0});
                    resolved_tokens.push_back(std::make_unique<LParenToken>(*lp));
                    state = ParseState::ExprStart;
                    break;
                }
                if (rp) {
                    throw ParseError(rp->position(), "insufficient operands for operator.");
                }
                if (comma) {
                    throw ParseError(comma->position(), "unexpected comma.");
                    break;
                }
                break;

            case ParseState::Function:
                if (!lp) throw ParseError(token->position(), "expected '(' after function name.");
                if (paren_stack.empty()) {
                    first_unclosed_pos = lp->position();
                }
                pending_funcs_token_pos.push(resolved_tokens.size());
                paren_stack.push({ true, pending_func->name(), pending_func->position(), 0 });
                resolved_tokens.push_back(std::make_unique<LParenToken>(*lp));
                state = ParseState::ExprStart;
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

        case ParseState::Function:
            throw ParseError(pending_func->position(), "expected '(' after function name.");
        }

        return resolved_tokens;
	}

}