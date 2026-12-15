#include "evaluator.h"
#include "errors.h"
#include "operator_registry.h"
#include "token.h"
#include <my/stack.h>
#include <my/vector.h>
#include <cassert>
#include <memory>

namespace translator {

	double Evaluator::evaluate(const my::vector<std::unique_ptr<Token>>& postfix) {
		if (postfix.empty()) {
			throw EvalError(0, "empty expression.");
		}

		my::stack<double> stack;
		for (const std::unique_ptr<Token>& token : postfix) {
			const NumberToken* num = dynamic_cast<const NumberToken*>(token.get());
			const ResolvedOperatorToken* op = dynamic_cast<const ResolvedOperatorToken*>(token.get());

			if (num) {
				stack.push(num->value());
				continue;
			}
			if (op) {
				const size_t n = op->concrete_arity();
				assert(stack.size() >= n && "evaluator unreachable state: insufficient operands on stack.");
				
				my::vector<double> args(n);
				for (size_t i = n; i-- > 0;) {
					args[i] = stack.top();
					stack.pop();
				}

				const OperatorProfile* profile = op->profile();
				assert(profile && "evaluator unreachable state: ResolvedOperatorToken without profile.");
				assert(profile->func && "evaluator unreachable state: OperatorProfile without function.");

				stack.push(profile->func(args, op->position()));
				continue;
			}
			assert(false && "evaluator unreachable state: unexpected token in postfix.");
		}
		assert(stack.size() == 1 && "evaluator unreachable state.");
		return stack.top();
	}

}
