#pragma once

#include "token.h"
#include <my/vector.h>
#include <memory>

namespace translator {

	class Evaluator {
	public:
		static double evaluate(const my::vector<std::unique_ptr<Token>>& postfix);
	};

}