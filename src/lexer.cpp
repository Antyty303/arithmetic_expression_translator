#include "lexer.h"
#include "errors.h"
#include "token.h"
#include <my/vector.h>
#include <cassert>
#include <charconv>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>


namespace translator {

	namespace {
		enum class LexState {
			Start, Less, Greater, Star, WordPart, IntZero, IntPart, Dot, FracPart
		};

		bool is_space(char c) noexcept {
			return c == ' ' || c == '\t' || c == '\n'
				|| c == '\r' || c == '\v' || c == '\f';
		}

		bool is_digit(char c) noexcept {
			return c >= '0' && c <= '9';
		}

		bool is_nonzero_digit(char c) noexcept {
			return c >= '1' && c <= '9';
		}

		bool is_alpha(char c) noexcept {
			return (c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '_');
		}

		bool is_alnum(char c) noexcept {
			return is_alpha(c) || is_digit(c);
		}

		bool is_single_digit_operator(char c) noexcept {
			return c == '+' || c == '-' || c == '/' || 
				   c == '~' || c == '&' || c == '^' || c == '|';
		}

		std::unique_ptr<Token> make_number_token(size_t position, const char* first, const char* last) {
			double value = 0.0;
			auto [ptr, er] = std::from_chars(first, last, value);

			if (er == std::errc::result_out_of_range) 
				throw LexError(position, "numeric literal out of double range");

			assert(er == std::errc{} && ptr == last && "lexer unreachable state");

			return std::make_unique<NumberToken>(position, value);
		}

		std::unique_ptr<Token> make_constant_token(size_t token_start, const char* first, const char* last) {
			return std::make_unique<ConstantToken>(token_start, std::string(first, last));
		}

		std::unique_ptr<Token> make_operator_token(size_t token_start, const char* first, const char* last) {
			return std::make_unique<OperatorToken>(token_start, std::string(first, last));
		}

		std::unique_ptr<Token> make_lparen_token(size_t token_start) {
			return std::make_unique<LParenToken>(token_start);
		}
		std::unique_ptr<Token> make_rparen_token(size_t token_start) {
			return std::make_unique<RParenToken>(token_start);
		}
		std::unique_ptr<Token> make_comma_token(size_t token_start) {
			return std::make_unique<CommaToken>(token_start);
		}
	}

	my::vector<std::unique_ptr<Token>> Lexer::tokenize(std::string_view string) {
		my::vector<std::unique_ptr<Token>> tokens;
		LexState state = LexState::Start;
		size_t token_start = 0;
		size_t dot_pos = 0;
		size_t i = 0;
		
		while (i < string.size()) {
			const char c = string[i];
			switch (state) {
			case LexState::Start:
				if (is_space(c)) { i++; break; }
				if (c == '0') { token_start = i; state = LexState::IntZero; i++; break; }
				if (is_nonzero_digit(c)) { token_start = i; state = LexState::IntPart; i++; break; }
				if (is_alpha(c)) { token_start = i; state = LexState::WordPart; i++; break; }
				if (c == '<') { token_start = i; state = LexState::Less; i++; break; }
				if (c == '>') { token_start = i; state = LexState::Greater; i++; break; }
				if (c == '*') { token_start = i; state = LexState::Star; i++; break; }
				if (is_single_digit_operator(c)) {
					tokens.push_back(make_operator_token(i, string.data() + i, string.data() + i + 1));
					i++; break;
				}
				if (c == '(') {
					tokens.push_back(make_lparen_token(i));
					i++; break;
				}
				if (c == ')') {
					tokens.push_back(make_rparen_token(i));
					i++; break;
				}
				if (c == ',') {
					tokens.push_back(make_comma_token(i));
					i++; break;
				}
				if (c == '.') throw LexError(i, "missing integer part.");
				throw LexError(i, "invalid character.");

			case LexState::Less:
				if (c == '<') {
					tokens.push_back(make_operator_token(token_start, string.data() + token_start, string.data() + i + 1));
					state = LexState::Start; i++;
				}
				else {
					throw LexError(token_start, "Invalid operator '<' (expected '<<').");
				}
				break;

			case LexState::Greater:
				if (c == '>') {
					tokens.push_back(make_operator_token(token_start, string.data() + token_start, string.data() + i + 1));
					state = LexState::Start; i++;
				}
				else {
					throw LexError(token_start, "Invalid operator '>' (expected '>>').");
				}
				break;

			case LexState::Star:
				if (c == '*') {
					tokens.push_back(make_operator_token(token_start, string.data() + token_start, string.data() + i + 1));
					state = LexState::Start; i++;
				}
				else {
					tokens.push_back(make_operator_token(token_start, string.data() + token_start, string.data() + i));
					state = LexState::Start;
				}
				break;

			case LexState::WordPart:
				if (is_alnum(c)) { i++; break; }
				if (c == '(') {
					tokens.push_back(make_operator_token(token_start, string.data() + token_start, string.data() + i));
					tokens.push_back(make_lparen_token(i));
					state = LexState::Start; i++; break;
				}
				tokens.push_back(make_constant_token(token_start, string.data() + token_start, string.data() + i));
				state = LexState::Start; 
				break;

			case LexState::IntZero:
				if (c == '.') { dot_pos = i; state = LexState::Dot; i++; break; }
				if (is_digit(c)) throw LexError(token_start, "leading zero.");
				tokens.push_back(make_number_token(token_start, string.data() + token_start, string.data() + i));
				state = LexState::Start;
				break;

			case LexState::IntPart:
				if (c == '.') { dot_pos = i; state = LexState::Dot; i++; break; }
				if (is_digit(c)) { i++; break; }
				tokens.push_back(make_number_token(token_start, string.data() + token_start, string.data() + i));
				state = LexState::Start;
				break;

			case LexState::Dot:
				if (is_digit(c)) { state = LexState::FracPart; i++; break; }
				throw LexError(dot_pos, "missing fractional part.");

			case LexState::FracPart:
				if (is_digit(c)) { i++; break; }
				tokens.push_back(make_number_token(token_start, string.data() + token_start, string.data() + i));
				state = LexState::Start;
				break;
			}
		}
		//EOF
		switch (state) {
		case LexState::Start:
			break;

		case LexState::Less:
			throw LexError(token_start, "Invalid operator '<' (expected '<<').");

		case LexState::Greater:
			throw LexError(token_start, "Invalid operator '>' (expected '>>').");

		case LexState::Star:
			tokens.push_back(make_operator_token(token_start, string.data() + token_start, string.data() + i));
			break;

		case LexState::WordPart:
			tokens.push_back(make_constant_token(token_start, string.data() + token_start, string.data() + i));
			break;

		case LexState::IntZero:
		case LexState::IntPart:
		case LexState::FracPart:
			tokens.push_back(make_number_token(token_start, string.data() + token_start, string.data() + i));
			break;

		case LexState::Dot:
			throw LexError(dot_pos, "missing fractional part.");
		}

		return tokens;
	}

}