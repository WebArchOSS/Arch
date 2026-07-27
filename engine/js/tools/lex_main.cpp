// Reads JS source from a file argument, or from stdin if none is given, and
// prints one line per token. Meant for manually poking at the lexer while
// it's being developed, not as a user-facing tool.

#include <fstream>
#include <iostream>
#include <sstream>

#include "archjs/lexer.h"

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

    archjs::Lexer lexer(std::move(source));
    bool saw_error = false;

    for (;;) {
        archjs::Token tok = lexer.next();

        std::cout << tok.line << ":" << tok.column << "\t" << archjs::to_string(tok.type);
        if (tok.type == archjs::TokenType::StringLiteral) {
            std::cout << "\t\"" << tok.string_value << "\"";
        } else if (tok.type == archjs::TokenType::TemplateLiteral) {
            for (const auto& part : tok.template_parts) {
                std::cout << (part.is_expression ? "\t${" : "\t\"") << part.text
                           << (part.is_expression ? "}" : "\"");
            }
        } else if (tok.type == archjs::TokenType::RegexLiteral) {
            std::cout << "\t/" << tok.regex_pattern << "/" << tok.regex_flags;
        } else if (tok.type == archjs::TokenType::NumericLiteral) {
            std::cout << "\t" << tok.numeric_value << (tok.is_big_int ? "n" : "");
        } else if (!tok.lexeme.empty()) {
            std::cout << "\t" << tok.lexeme;
        }
        if (tok.type == archjs::TokenType::Invalid) {
            std::cout << "\t(" << tok.error_message << ")";
            saw_error = true;
        }
        std::cout << "\n";

        if (tok.type == archjs::TokenType::EndOfFile) break;
    }

    return saw_error ? 1 : 0;
}
