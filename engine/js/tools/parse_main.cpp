// Reads a single JS expression from a file argument, or stdin if none is
// given, and prints its parsed AST. Meant for manually poking at the
// parser while it's being developed, not as a user-facing tool.

#include <fstream>
#include <iostream>
#include <sstream>

#include "archjs/parser.h"

namespace {

std::string read_all(std::istream& in) {
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

}  // namespace

int main(int argc, char** argv) {
    std::string source;

    if (argc > 1) {
        std::ifstream file(argv[1]);
        if (!file) {
            std::cerr << "could not open " << argv[1] << "\n";
            return 1;
        }
        source = read_all(file);
    } else {
        source = read_all(std::cin);
    }

    archjs::Parser parser(std::move(source));
    archjs::NodePtr ast = parser.parse_expression();

    if (parser.had_error()) {
        std::cerr << "parse error: " << parser.error_message() << "\n";
        return 1;
    }
    if (!parser.at_end()) {
        std::cerr << "warning: trailing input after the parsed expression\n";
    }

    std::cout << archjs::dump(ast.get()) << "\n";
    return 0;
}
