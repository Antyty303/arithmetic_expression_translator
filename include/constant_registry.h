#pragma once

#include <my/vector.h>
#include <string>
#include <string_view>

namespace translator {

	struct ConstantProfile {
		std::string name;
		double value;
	};

	class ConstantRegistry {
	private:
		my::vector<ConstantProfile> profiles_;

		ConstantRegistry();
		~ConstantRegistry() = default;

	public:
		ConstantRegistry(const ConstantRegistry&) = delete;
		ConstantRegistry& operator=(const ConstantRegistry&) = delete;
		ConstantRegistry(ConstantRegistry&&) = delete;
		ConstantRegistry& operator=(ConstantRegistry&&) = delete;

		static const ConstantRegistry& instance();

		const ConstantProfile* find(std::string_view name) const noexcept;

	};

}