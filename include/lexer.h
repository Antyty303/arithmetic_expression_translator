#pragma once

#include "token.h"
#include <my/vector.h>
#include <memory>
#include <string_view>

namespace translator {
	
	class Lexer {
	public:
		static my::vector<std::unique_ptr<Token>> tokenize(std::string_view string);
	};

}