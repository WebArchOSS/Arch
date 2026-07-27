#pragma once

#include <cstddef>
#include <string>
#include <vector>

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
    RegexLiteral,
    Punctuator,
    Invalid,
};

// Why a NumericLiteral token failed to parse to a clean double, if it did.
enum class NumericError {
    None,
    LegacyOctalInStrictContext,
    MalformedNumericSeparator,
};

// Why a StringLiteral or TemplateLiteral chunk used a legacy escape form
// that strict-mode JS forbids. The token is still decoded successfully;
// this just flags that a strict-mode parser should reject it.
enum class StringError {
    None,
    LegacyOctalEscape,
};

// One piece of a template literal: either a literal text chunk (escapes
// already resolved) or the raw source text of a `${...}` substitution,
// exclusive of the `${` and `}` delimiters. Substitution text is not
// tokenized here; a parser will lex it separately once one exists.
struct TemplatePart {
    bool is_expression = false;
    std::string text;
};

struct Token {
    TokenType type = TokenType::Invalid;

    // Exact source text for this token, quotes/backticks/slashes included,
    // EXCEPT for Identifier and Keyword: if the identifier used a \u
    // escape, lexeme holds the decoded name instead of the raw source,
    // since that is what actually identifies it to a parser.
    std::string lexeme;

    // Populated for StringLiteral: the value after escape sequences are
    // resolved. Not used for TemplateLiteral; see template_parts instead.
    std::string string_value;
    StringError string_error = StringError::None;

    // Populated for TemplateLiteral.
    std::vector<TemplatePart> template_parts;

    // Populated for NumericLiteral.
    double numeric_value = 0.0;
    bool is_big_int = false;
    NumericError numeric_error = NumericError::None;

    // Populated for RegexLiteral: pattern excludes the delimiting slashes,
    // flags is whatever identifier-like text follows the closing slash.
    // Neither is validated against real regex/flag grammar here.
    std::string regex_pattern;
    std::string regex_flags;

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
