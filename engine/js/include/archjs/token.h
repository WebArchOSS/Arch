#pragma once

#include <cstddef>
#include <string>

namespace archjs {

// A reserved word gets its own token type at the lexer stage because it can
// never be an identifier. Contextual keywords (let, async, static, of, as,
// from, get, set) stay as Identifier; the parser resolves their meaning from
// surrounding syntax, since JS allows them as ordinary identifiers in sloppy
// contexts.
enum class TokenType {
    EndOfFile,
    Identifier,
    Keyword,
    NumericLiteral,
    StringLiteral,
    TemplateLiteral,
    Punctuator,
    Invalid,
};

// Why a NumericLiteral token failed to parse to a clean double, if it did.
enum class NumericError {
    None,
    LegacyOctalInStrictContext,
    MalformedNumericSeparator,
    UnterminatedBigIntSuffix,
};

struct Token {
    TokenType type = TokenType::Invalid;

    // Exact source text for this token, separators and quotes included.
    std::string lexeme;

    // Populated for StringLiteral and TemplateLiteral: the value after
    // escape sequences are resolved. For TemplateLiteral this is only the
    // literal's own text; substitutions are not implemented yet (see
    // Lexer::read_template_literal).
    std::string string_value;

    // Populated for NumericLiteral.
    double numeric_value = 0.0;
    bool is_big_int = false;
    NumericError numeric_error = NumericError::None;

    // 1-based line and column of the token's first character.
    int line = 1;
    int column = 1;

    // True if a line terminator appears anywhere between this token and the
    // previous one. Needed later for automatic semicolon insertion.
    bool newline_before = false;

    // Human-readable diagnostic when type == Invalid.
    std::string error_message;
};

const char* to_string(TokenType type);

}  // namespace archjs
