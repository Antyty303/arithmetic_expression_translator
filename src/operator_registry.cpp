#include "operator_registry.h"
#include "errors.h"
#include <my/vector.h>
#include <limits>
#include <string>
#include <string_view>

namespace translator {

	const OperatorRegistry& OperatorRegistry::instance() {
		static OperatorRegistry reg;
		return reg;
	}

	OperatorRegistry::OperatorRegistry() {
		profiles_ = {
			// Унарные (приоритет 3)
			{ "+", 1, 1, 3, Associativity::Left, 
				[](const my::vector<double>& args, std::size_t) {
					return args[0];
				}
			},
			{ "-", 1, 1, 3, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return -args[0];
				}
			},

			// Бинарные (приоритет 2)
			{ "*", 2, 2, 2, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return args[0] * args[1];
				}
			},
			{ "/", 2, 2, 2, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
				if (args[1] == 0.0) throw EvalError(position, "division by zero.");
					return args[0] / args[1];
				}
			 },

			// Бинарные (приоритет 1)
			{ "+", 2, 2, 1, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return args[0] + args[1];
				}
			 },
			{ "-", 2, 2, 1, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return args[0] - args[1];
				}
			 },
		};
	}

	const OperatorProfile* OperatorRegistry::find(std::string_view name, size_t arity) const noexcept {
		for (const OperatorProfile& p : profiles_) {
			if (p.name == name && p.accepts(arity)) {
				return &p;
			}
		}
		return nullptr;
	}

	bool OperatorRegistry::contains(std::string_view name) const noexcept {
		for (const OperatorProfile& p : profiles_) {
			if (p.name == name) return true;
		}
		return false;
	}

	my::vector<const OperatorProfile*> OperatorRegistry::get_profiles(std::string_view name) const {
		my::vector<const OperatorProfile*> result;
		for (const OperatorProfile& p : profiles_) {
			if (p.name == name) result.push_back(&p);
		}
		return result;
	}

}