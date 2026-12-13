#include "postfix_converter.h"
#include "operator_registry.h"
#include "token.h"
#include <my/stack.h>
#include <my/vector.h>
#include <memory>

namespace translator {

	namespace {
        bool should_pop(const ResolvedOperatorToken* top, const ResolvedOperatorToken* cur) {
            int top_priority = top->profile()->priority;
            int cur_priority = cur->profile()->priority;
            if (top_priority != cur_priority) return top_priority > cur_priority;
            return cur->profile()->assoc == Associativity::Left;
        }
	}

	my::vector<std::unique_ptr<Token>> PostfixConverter::convert(const my::vector<std::unique_ptr<Token>>& tokens) {
        my::vector<std::unique_ptr<Token>> postfix;
        postfix.reserve(tokens.size());
        my::stack<const Token*> op_stack;

        const LParenToken dummy_paren(0);
        op_stack.push(&dummy_paren);

        for (const std::unique_ptr<Token>& token : tokens) {
            const NumberToken* num = dynamic_cast<const NumberToken*>(token.get());
            const ResolvedConstantToken* cnst = dynamic_cast<const ResolvedConstantToken*>(token.get());
            const LParenToken* lp = dynamic_cast<const LParenToken*>(token.get());
            const RParenToken* rp = dynamic_cast<const RParenToken*>(token.get());
            const CommaToken* comma = dynamic_cast<const CommaToken*>(token.get());
            const ResolvedOperatorToken* op = dynamic_cast<const ResolvedOperatorToken*>(token.get());

            if (cnst) {
                postfix.push_back(std::make_unique<ResolvedConstantToken>(*cnst));
                continue;
            }
            if (num) {
                postfix.push_back(std::make_unique<NumberToken>(*num));
                continue;
            }
            if (lp) {
                op_stack.push(token.get());
                continue;
            }
            if (rp) {
                while (!dynamic_cast<const LParenToken*>(op_stack.top())) {
                    const ResolvedOperatorToken* top = dynamic_cast<const ResolvedOperatorToken*>(op_stack.top());
                    postfix.push_back(std::make_unique<ResolvedOperatorToken>(*top));
                    op_stack.pop();
                }
                op_stack.pop();
                continue;
            }
            if (comma) {
                while (!dynamic_cast<const LParenToken*>(op_stack.top())) {
                    const ResolvedOperatorToken* top = dynamic_cast<const ResolvedOperatorToken*>(op_stack.top());
                    postfix.push_back(std::make_unique<ResolvedOperatorToken>(*top));
                    op_stack.pop();
                }
                continue;
            }
            if (op) {
                while (!dynamic_cast<const LParenToken*>(op_stack.top())) {
                    const ResolvedOperatorToken* top = dynamic_cast<const ResolvedOperatorToken*>(op_stack.top());
                    if (!should_pop(top, op)) break;
                    postfix.push_back(std::make_unique<ResolvedOperatorToken>(*top));
                    op_stack.pop();
                }
                op_stack.push(token.get());
                continue;
            }
        }
        //EOF
        while (!dynamic_cast<const LParenToken*>(op_stack.top())) {
            const ResolvedOperatorToken* top = dynamic_cast<const ResolvedOperatorToken*>(op_stack.top());
            postfix.push_back(std::make_unique<ResolvedOperatorToken>(*top));
            op_stack.pop();
        }
        op_stack.pop();

        return postfix;
	}

}