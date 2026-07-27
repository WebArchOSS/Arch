#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "archjs/token.h"

namespace archjs {

// Converts JS source text into a stream of tokens.
//
// Honest, tested simplifications rather than silently faked behavior:
//   - Regex-vs-divide disambiguation uses the standard heuristic of
//     tracking whether the previous token leaves an expression "expected"
//     next (see update_regex_allowed). This gets ordinary code right, but
//     genuinely correct disambiguation of `++`/`--` as prefix vs postfix in
//     one specific position is a parser-level question; this lexer keeps
//     regex-allowed state unchanged across `++`/`--` rather than guessing,
//     which matches the common case.
//   - Unicode identifiers are accepted via a byte-range heuristic (any byte
//     with the top bit set counts as an identifier character) rather than
//     real Unicode ID_Start/ID_Continue property tables. This will accept
//     a few non-identifier Unicode characters that real JS would reject,
//     but will not reject genuine Unicode letters, which matters more in
//     practice. `\uXXXX` and `\u{X...}` escapes in identifier position are
//     decoded properly, not approximated.
//   - `${...}` substitutions inside template literals are split out into
//     Token::template_parts, with nested braces, strings, and nested
//     template literals inside a substitution all handled correctly, by
//     recursively reusing this same lexer. The substitution's own text is
//     not tokenized further here; a parser will lex that text separately
//     once one exists.
//   - Legacy octal numeric literals and legacy octal string escapes are
//     parsed and given a real value, with an error flag set, rather than
//     rejected outright, since this lexer targets strict-mode JS only and
//     a caller can decide what to do with the flag.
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

    // Tracks whether the token just produced leaves an expression expected
    // next (see the class comment). Starts true: a file can begin with a
    // regex literal used as a statement.
    bool regex_allowed_ = true;

    bool at_end() const;
    char peek(size_t offset = 0) const;
    char advance();
    bool match(char expected);

    // Advances past whitespace and comments. Updates pending_newline_ and
    // pending_unterminated_comment_ rather than returning them, since next()
    // needs both after calling this once.
    void skip_whitespace_and_comments();

    void update_regex_allowed(const Token& tok);

    Token read_identifier_or_keyword(int start_line, int start_col);
    Token read_number(int start_line, int start_col);
    Token read_string(char quote, int start_line, int start_col);
    Token read_template_literal(int start_line, int start_col);
    Token read_regex_literal(int start_line, int start_col);
    Token read_punctuator(int start_line, int start_col);
    Token make_invalid(const std::string& message, int start_line, int start_col);

    // Assumes the leading backslash has already been consumed. Decodes one
    // escape (of any kind valid in a string or template literal) and
    // appends the result to out. Shared by read_string and
    // read_template_literal. Sets tok.type/error_message/string_error on
    // failure rather than returning a status, since callers already have a
    // Token in progress to report through.
    void read_escape_sequence(std::string& out, Token& tok);

    // Assumes "\u" has already been consumed. Decodes \uXXXX or \u{X...}
    // into UTF-8 bytes appended to out. Returns false, leaving out
    // unchanged, if the escape is malformed. Shared by read_escape_sequence
    // and identifier escape handling, since both forms use the same
    // \u syntax.
    bool read_unicode_escape(std::string& out);

    static bool is_identifier_start(char c);
    static bool is_identifier_part(char c);
    static bool is_line_terminator(char c);
};

}  // namespace archjs
