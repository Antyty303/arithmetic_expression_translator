#pragma once

#include <string>
#include <utility>

namespace translator {

	struct OperatorProfile; //forward declaration

	class Token {
	private:
		size_t position_;

	protected:
		explicit Token(size_t position) noexcept : position_(position) {}

		Token(const Token&) = default;
		Token& operator=(const Token&) = default;

	public:
		size_t position() const noexcept { return position_; }

		virtual ~Token() = default;
	};

	class NumberToken : public Token {
	private:
		double value_;

	public:
		NumberToken(size_t position, double value) noexcept 
			: Token(position), value_(value) {}

		double value() const noexcept { return value_; }
	};

	class ConstantToken final : public Token {
	private:
		std::string name_;

	public:
		ConstantToken(size_t position, std::string name)
			: Token(position), name_(std::move(name)) {
		}

		const std::string& name() const noexcept { return name_; }
	};

	class ResolvedConstantToken final : public NumberToken {
	private:
		std::string name_;

	public:
		ResolvedConstantToken(size_t position, std::string name, double value)
			: NumberToken(position, value), name_(std::move(name)) {}

		const std::string& name() const noexcept { return name_; }
	};

	class OperatorToken : public Token {
	private:
		std::string name_;

	public:
		OperatorToken(size_t position, std::string name) 
			: Token(position), name_(std::move(name)) {}

		const std::string& name() const noexcept { return name_; }
	};

	class ResolvedOperatorToken final : public OperatorToken {
	private:
		const OperatorProfile* profile_;
		size_t concrete_arity_;

	public:
		ResolvedOperatorToken(size_t position, std::string name, const OperatorProfile* profile, size_t concrete_arity)
			: OperatorToken(position, std::move(name)), profile_(profile), concrete_arity_(concrete_arity) {}

		const OperatorProfile* profile() const noexcept { return profile_; }
		size_t concrete_arity() const noexcept { return concrete_arity_; }
	};

	class LParenToken final : public Token {
	public:
		explicit LParenToken(size_t position) noexcept : Token(position) {}
	};

	class RParenToken final : public Token {
	public:
		explicit RParenToken(size_t position) noexcept : Token(position) {}
	};

	class CommaToken final : public Token {
	public:
		explicit CommaToken(size_t position) noexcept : Token(position) {}
	};

}