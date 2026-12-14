#include "operator_registry.h"
#include "errors.h"
#include <my/vector.h>
#include <cmath>
#include <limits>
#include <string>
#include <string_view>

namespace translator {

	namespace {
		double return_if_finite(double val, size_t position, const std::string& err_msg) {
			if (!std::isfinite(val)) throw EvalError(position, err_msg);
			return val;
		}
	}

	const OperatorRegistry& OperatorRegistry::instance() {
		static OperatorRegistry reg;
		return reg;
	}

	OperatorRegistry::OperatorRegistry() {
		profiles_ = {
			// Функции (приоритет 5)
			{ "sqrt", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] < 0.0) throw EvalError(position, "sqrt: argument must be non-negative.");
					return std::sqrt(args[0]);
				}
			},
			{ "sin", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) { 
					return std::sin(args[0]);
				}
			},
			{ "cos", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return std::cos(args[0]);
				}
			},
			{ "tan", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					return return_if_finite(std::tan(args[0]), position, "tan: result is not finite.");
				}
			},
			{ "arcsin", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] < -1.0 || args[0] > 1.0) throw EvalError(position, "arcsin: argument must be in [-1, 1].");
					return std::asin(args[0]);
				}
			},
			{ "arccos", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] < -1.0 || args[0] > 1.0) throw EvalError(position, "arccos: argument must be in [-1, 1].");
					return std::acos(args[0]);
				}
			},
			{ "arctan", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return std::atan(args[0]);
				}
			},
			{ "exp", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					return return_if_finite(std::exp(args[0]), position, "exp: result is not finite.");
				}
			},
			{ "log", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] <= 0.0) throw EvalError(position, "log: argument must be positive.");
					return std::log(args[0]);
				}
			},
			{ "log2", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] <= 0.0) throw EvalError(position, "log2: argument must be positive.");
					return std::log2(args[0]);
				}
			},
			{ "log10", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] <= 0.0) throw EvalError(position, "log10: argument must be positive.");
					return std::log10(args[0]);
				}
			},
			{ "abs", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return std::fabs(args[0]);
				}
			},
			{ "floor", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return std::floor(args[0]);
				}
			},
			{ "ceil", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return std::ceil(args[0]);
				}
			},
			{ "round", 1, 1, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return std::round(args[0]);
				}
			},
			{ "max", 1, OperatorProfile::kMaxArity, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					double max = args[0];
					for (size_t i = 1; i < args.size(); i++) 
						if (args[i] > max) max = args[i];
					return max;
				}
			},
			{ "min", 1, OperatorProfile::kMaxArity, 5, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					double min = args[0];
					for (size_t i = 1; i < args.size(); i++)
						if (args[i] < min) min = args[i];
					return min;
				}
			},

			// Унарные (приоритет 4)
			{ "+", 1, 1, 4, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return args[0];
				}
			},
			{ "-", 1, 1, 4, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return -args[0];
				}
			},
			{ "~", 1, 1, 4, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					return static_cast<double>(~static_cast<long long>(args[0]));
				}
			},

			// Степень (приоритет 3)
			{ "pow", 2, 2, 3, Associativity::Right,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] == 0.0 && args[1] < 0.0) throw EvalError(position, "pow: zero raised to a negative power.");
					if (args[0] < 0.0 && std::trunc(args[1]) != args[1]) throw EvalError(position, "pow: negative base with non-integer exponent.");
					return return_if_finite(std::pow(args[0], args[1]), position, "pow: result is not finite.");
				}
			},
			{ "**", 2, 2, 3, Associativity::Right,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[0] == 0.0 && args[1] < 0.0) throw EvalError(position, "**: zero raised to a negative power.");
					if (args[0] < 0.0 && std::trunc(args[1]) != args[1]) throw EvalError(position, "**: negative base with non-integer exponent.");
					return return_if_finite(std::pow(args[0], args[1]), position, "**: result is not finite.");
				}
			},

			// Бинарные (приоритет 2)
			{ "*", 2, 2, 2, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					return return_if_finite(args[0] * args[1], position, "*: result is not finite.");
				}
			},
			{ "/", 2, 2, 2, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					if (args[1] == 0.0) throw EvalError(position, "division by zero.");
					return return_if_finite(args[0] / args[1], position, "/: result is not finite.");
				}
			},

			// Бинарные (приоритет 1)
			{ "+", 2, 2, 1, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					return return_if_finite(args[0] + args[1], position, "+: result is not finite.");
				}
			},
			{ "-", 2, 2, 1, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					return return_if_finite(args[0] - args[1], position, "-: result is not finite.");
				}
			},

			// Побитовый сдвиг (приоритет 0)
			{ "<<", 2, 2, 0, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					long long val = static_cast<long long>(args[0]);
					long long shift = static_cast<long long>(args[1]);
					if (shift < 0 || shift >= 64) throw EvalError(position, "shift amount out of range.");
					return static_cast<double>(val << shift);
				}
			},
			{ ">>", 2, 2, 0, Associativity::Left,
				[](const my::vector<double>& args, std::size_t position) {
					long long val = static_cast<long long>(args[0]);
					long long shift = static_cast<long long>(args[1]);
					if (shift < 0 || shift >= 64) throw EvalError(position, "shift amount out of range.");
					return static_cast<double>(val >> shift);
				}
			},

			// Побитовое AND (приоритет -1)
			{ "&", 2, 2, -1, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					long long src1 = static_cast<long long>(args[0]);
					long long src2 = static_cast<long long>(args[1]);
					return static_cast<double>(src1 & src2);
				}
			},

			// Побитовое XOR (приоритет -2)
			{ "^", 2, 2, -2, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					long long src1 = static_cast<long long>(args[0]);
					long long src2 = static_cast<long long>(args[1]);
					return static_cast<double>(src1 ^ src2);
				}
			},
			
			// Побитовое OR (приоритет -3)
			{ "|", 2, 2, -3, Associativity::Left,
				[](const my::vector<double>& args, std::size_t) {
					long long src1 = static_cast<long long>(args[0]);
					long long src2 = static_cast<long long>(args[1]);
					return static_cast<double>(src1 | src2);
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