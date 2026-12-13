#include "constant_registry.h"
#include <my/vector.h>
#include <numbers>
#include <string_view>

namespace translator {

	const ConstantRegistry& ConstantRegistry::instance() {
		static ConstantRegistry reg;
		return reg;
	}

	ConstantRegistry::ConstantRegistry() {
		profiles_ = {
			{ "pi", std::numbers::pi_v<double>},
			{ "e", std::numbers::e_v<double>},
			{ "ln2", std::numbers::ln2_v<double>},
			{ "ln10", std::numbers::ln10_v<double>},
			{ "sqrt2", std::numbers::sqrt2_v<double>},
			{ "phi", std::numbers::phi_v<double>}
		};
	}

	const ConstantProfile* ConstantRegistry::find(std::string_view name) const noexcept {
		for (const ConstantProfile& p : profiles_) {
			if (p.name == name) {
				return &p;
			}
		}
		return nullptr;
	}
}