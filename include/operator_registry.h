#pragma once

#include <my/vector.h>
#include <limits>
#include <string>
#include <string_view>

namespace translator {

	enum class Associativity {
		Left, Right
	};

	struct OperatorProfile {
		using EvalFunc = double(*)(const my::vector<double>& args, std::size_t position);
		static constexpr size_t kMaxArity = std::numeric_limits<size_t>::max();

		std::string name;
		size_t min_arity;
		size_t max_arity;
		int priority;
		Associativity assoc;
		EvalFunc func;

		bool accepts(size_t arity) const noexcept {
			return arity >= min_arity && arity <= max_arity;
		}
	};

	class OperatorRegistry {
	private:
		my::vector<OperatorProfile> profiles_;

		OperatorRegistry();
		~OperatorRegistry() = default;

	public:
		OperatorRegistry(const OperatorRegistry&) = delete;
		OperatorRegistry& operator=(const OperatorRegistry&) = delete;
		OperatorRegistry(OperatorRegistry&&) = delete;
		OperatorRegistry& operator=(OperatorRegistry&&) = delete;

		static const OperatorRegistry& instance();

		//Поиск профиля по имени и конкретной арности. Возвращает nullptr, если подходящий профиль не найден
		const OperatorProfile* find(std::string_view name, size_t arity) const noexcept;

		//Есть ли вообще операция с таким именем
		bool contains(std::string_view name) const noexcept;

		//Все профили с данным именем. Возвращает пустой вектор, если имя неизвестно
		my::vector<const OperatorProfile*> get_profiles(std::string_view name) const;
	};

}