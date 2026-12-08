#pragma once

#include "token.h"
#include <my/vector.h>
#include <memory>

namespace translator {

	class Parser {
	public:
		static my::vector<std::unique_ptr<Token>> parse(const my::vector<std::unique_ptr<Token>>& tokens);
	};

}