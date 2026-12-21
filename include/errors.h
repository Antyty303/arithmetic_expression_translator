#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace translator {

	class TranslatorError : public std::runtime_error {
	private:
		size_t position_;
		std::string description_;

		static std::string format(size_t position, const std::string& description) {
			return "Error at pos " + std::to_string(position + 1) + ": " + description;
		}

	public:
		TranslatorError(size_t position, std::string description)
			: std::runtime_error(format(position, description)), position_(position), description_(std::move(description)) {}

		size_t position() const noexcept { return position_; }
		const std::string& description() const noexcept { return description_; }
	};

	class LexError final : public TranslatorError {
	public:
		using TranslatorError::TranslatorError; //Наследование конструкторов
	};

	class ParseError final : public TranslatorError {
	public:
		using TranslatorError::TranslatorError;
	};

	class EvalError final : public TranslatorError {
	public:
		using TranslatorError::TranslatorError;
	};

	inline std::string format_error_with_context(const TranslatorError& err, std::string_view source) {
		std::string result = err.what();
		result += "\n  " + std::string(source) + "\n  " + std::string(err.position(), ' ') + "^";
		return result;
	}
}