#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "archjs/token.h"

namespace archjs {

// Converts JS source text into a stream of tokens.
//
// Known gaps, tracked as follow-up work rather than silently faked:
//   - Regex literals are not recognized. `/` always lexes as the division
//     or divide-assign punctuator. Telling a regex literal apart from
//     division depends on grammatical context (what token came before),
//     which belongs to the parser, not the lexer, in most real-world
//     designs. The parser will need to re-lex when it expects an
//     expression and sees `/`.
//   - Template literals are read as one flat token. `${ ... }`
//     substitutions inside them are not parsed out yet.
//   - Identifiers are ASCII-only plus `_` and `$`. Unicode identifiers and
//     `\uXXXX` escapes in identifier position are not handled.
//   - Legacy octal literals (`0755`) and octal escapes in strings are
//     rejected rather than parsed, since they are invalid in strict-mode
//     JS, which is the only mode this lexer targets for now.
class Lexer {
public:
    explicit Lexer(std::string source);

    // Returns the next token and advances past it. Returns an EndOfFile
    // token forever once the input is exhausted, rather than throwing.
    Token next();

    // Convenience for tests and the CLI tool: tokenizes everything,
    // including the final EndOfFile token.
    std::vector<Token> tokenize_all();

private:
    std::string source_;
    size_t pos_ = 0;
    int line_ = 1;
    int column_ = 1;

    // Set by skip_whitespace_and_comments(), consumed by next().
    bool pending_newline_ = false;
    bool pending_unterminated_comment_ = false;

    bool at_end() const;
    char peek(size_t offset = 0) const;
    char advance();
    bool match(char expected);

    // Advances past whitespace and comments. Updates pending_newline_ and
    // pending_unterminated_comment_ rather than returning them, since next()
    // needs both after calling this once.
    void skip_whitespace_and_comments();

    Token read_identifier_or_keyword(int start_line, int start_col);
    Token read_number(int start_line, int start_col);
    Token read_string(char quote, int start_line, int start_col);
    Token read_template_literal(int start_line, int start_col);
    Token read_punctuator(int start_line, int start_col);
    Token make_invalid(const std::string& message, int start_line, int start_col);

    static bool is_identifier_start(char c);
    static bool is_identifier_part(char c);
    static bool is_line_terminator(char c);
};

}  // namespace archjs
