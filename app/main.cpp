#include "errors.h"
#include "evaluator.h"
#include "lexer.h"
#include "parser.h"
#include "postfix_converter.h"
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace translator;

bool should_skip(const std::string& line) {
    for (char c : line) {
        if (c == ' ' || c == '\t') continue;
        if (c == '#') return true;
        else return false;
    }
    return true;
}

void process(const std::string& line) {
    try {
        auto tokens = Lexer::tokenize(line);
        auto resolved_tokens = Parser::parse(tokens);
        auto postfix = PostfixConverter::convert(resolved_tokens);
        double result = Evaluator::evaluate(postfix);

        std::cout << std::setprecision(15) << result << '\n';
    }
    catch (const TranslatorError& err) {
        std::cout.flush();
        std::cerr << format_error_with_context(err, line) << '\n';
    }
    catch (const std::exception& err) {
        std::cout.flush();
        std::cerr << "Fatal error: " << err.what() << '\n';
    }
}

int run_repl() {
    std::string line;
    while (true) {
        std::cout << ">>> " << std::flush;
        if (!std::getline(std::cin, line)) return 0;
        if (!should_skip(line)) process(line);
    }
}

int run_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: failed to open file '" << path << "'\n";
        return 1;
    }

    std::string line;
    size_t line_number = 1;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!should_skip(line)) {
            std::cout << "line " << line_number << ": ";
            process(line);
        }
        line_number++;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc == 1) return run_repl();
    if (argc == 2) return run_file(argv[1]);
    
    std::cerr << "Usage: " << argv[0] << " [file.txt]\n";
    return 1;
}