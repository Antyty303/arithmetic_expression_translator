#pragma once

#include "token.h"
#include <my/vector.h>
#include <memory>

namespace translator {

	class PostfixConverter {
	public:
		static my::vector<std::unique_ptr<Token>> convert(const my::vector<std::unique_ptr<Token>>& tokens);
	};

}