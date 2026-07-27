#include "archjs/lexer.h"

#include <algorithm>
#include <cstdlib>
#include <unordered_set>

namespace archjs {

namespace {

const std::unordered_set<std::string>& reserved_words() {
    static const std::unordered_set<std::string> words = {
        "break",    "case",     "catch",    "class",  "const",   "continue",
        "debugger", "default",  "delete",   "do",     "else",    "export",
        "extends",  "false",    "finally",  "for",    "function", "if",
        "import",   "in",       "instanceof", "new",  "null",    "return",
        "super",    "switch",   "this",     "throw",  "true",    "try",
        "typeof",   "var",      "void",     "while",  "with",    "yield",
    };
    return words;
}

// Keywords that are themselves complete values: a `/` immediately after one
// of these is division, not the start of a regex literal.
const std::unordered_set<std::string>& value_like_keywords() {
    static const std::unordered_set<std::string> words = {
        "this", "true", "false", "null", "super",
    };
    return words;
}

bool is_decimal_digit(char c) { return c >= '0' && c <= '9'; }
bool is_hex_digit(char c) {
    return is_decimal_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
bool is_octal_digit(char c) { return c >= '0' && c <= '7'; }
bool is_binary_digit(char c) { return c == '0' || c == '1'; }

int hex_digit_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return 0;
}

// Encodes a Unicode code point as UTF-8. Does not combine surrogate pairs
// written as two separate \uD800-\uDFFF escapes; each is encoded on its own,
// which is a known gap for astral characters written that way.
void append_utf8(std::string& out, unsigned long code_point) {
    if (code_point <= 0x7F) {
        out += static_cast<char>(code_point);
    } else if (code_point <= 0x7FF) {
        out += static_cast<char>(0xC0 | (code_point >> 6));
        out += static_cast<char>(0x80 | (code_point & 0x3F));
    } else if (code_point <= 0xFFFF) {
        out += static_cast<char>(0xE0 | (code_point >> 12));
        out += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code_point & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (code_point >> 18));
        out += static_cast<char>(0x80 | ((code_point >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code_point & 0x3F));
    }
}

// Accumulates digits (ignoring '_' separators) into a double. Large
// integers lose precision the same way a real JS Number would once they
// exceed 2^53; this is not exact BigInt arithmetic.
double parse_integer_digits(const std::string& digits, int base) {
    double value = 0.0;
    for (char c : digits) {
        int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = 10 + (c - 'a');
        else if (c >= 'A' && c <= 'F') d = 10 + (c - 'A');
        else continue;  // '_' separator
        value = value * base + d;
    }
    return value;
}

}  // namespace

const char* to_string(TokenType type) {
    switch (type) {
        case TokenType::EndOfFile: return "EndOfFile";
        case TokenType::Identifier: return "Identifier";
        case TokenType::Keyword: return "Keyword";
        case TokenType::NumericLiteral: return "NumericLiteral";
        case TokenType::StringLiteral: return "StringLiteral";
        case TokenType::TemplateLiteral: return "TemplateLiteral";
        case TokenType::RegexLiteral: return "RegexLiteral";
        case TokenType::Punctuator: return "Punctuator";
        case TokenType::Invalid: return "Invalid";
    }
    return "Unknown";
}

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

bool Lexer::at_end() const { return pos_ >= source_.size(); }

char Lexer::peek(size_t offset) const {
    size_t idx = pos_ + offset;
    return idx < source_.size() ? source_[idx] : '\0';
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

bool Lexer::match(char expected) {
    if (at_end() || source_[pos_] != expected) return false;
    advance();
    return true;
}

bool Lexer::is_line_terminator(char c) {
    // \u2028 and \u2029 are also JS line terminators; this lexer scans raw
    // bytes without decoding UTF-8, so they are not recognized here.
    return c == '\n' || c == '\r';
}

bool Lexer::is_identifier_start(char c) {
    // The >= 0x80 branch is the Unicode heuristic described in the class
    // comment: any byte belonging to a multi-byte UTF-8 sequence (lead or
    // continuation) counts, without validating Unicode identifier
    // properties. \u escapes are handled separately in next()'s dispatch
    // and in read_identifier_or_keyword, since a bare backslash does not
    // satisfy this check.
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$' ||
           static_cast<unsigned char>(c) >= 0x80;
}

bool Lexer::is_identifier_part(char c) {
    return is_identifier_start(c) || is_decimal_digit(c);
}

void Lexer::skip_whitespace_and_comments() {
    pending_newline_ = false;
    pending_unterminated_comment_ = false;

    for (;;) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\v' || c == '\f') {
            advance();
        } else if (is_line_terminator(c)) {
            pending_newline_ = true;
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!at_end() && !is_line_terminator(peek())) advance();
        } else if (c == '/' && peek(1) == '*') {
            advance();
            advance();
            bool closed = false;
            while (!at_end()) {
                if (peek() == '*' && peek(1) == '/') {
                    advance();
                    advance();
                    closed = true;
                    break;
                }
                if (is_line_terminator(peek())) pending_newline_ = true;
                advance();
            }
            if (!closed) pending_unterminated_comment_ = true;
        } else {
            break;
        }
    }
}

void Lexer::update_regex_allowed(const Token& tok) {
    switch (tok.type) {
        case TokenType::Identifier:
        case TokenType::NumericLiteral:
        case TokenType::StringLiteral:
        case TokenType::TemplateLiteral:
        case TokenType::RegexLiteral:
            regex_allowed_ = false;
            return;
        case TokenType::Keyword:
            regex_allowed_ = !value_like_keywords().count(tok.lexeme);
            return;
        case TokenType::Punctuator:
            if (tok.lexeme == ")" || tok.lexeme == "]") {
                regex_allowed_ = false;
            } else if (tok.lexeme == "++" || tok.lexeme == "--") {
                // Ambiguous (prefix vs postfix): leave unchanged. See the
                // class comment.
            } else {
                regex_allowed_ = true;  // includes '}', '(', '{', operators
            }
            return;
        default:
            return;  // EndOfFile, Invalid: leave unchanged
    }
}

Token Lexer::next() {
    skip_whitespace_and_comments();
    bool newline_before = pending_newline_;
    int start_line = line_;
    int start_col = column_;

    Token tok;

    if (pending_unterminated_comment_) {
        tok = make_invalid("unterminated block comment", start_line, start_col);
    } else if (at_end()) {
        tok.type = TokenType::EndOfFile;
        tok.line = start_line;
        tok.column = start_col;
    } else {
        char c = peek();
        if (is_identifier_start(c) || (c == '\\' && peek(1) == 'u')) {
            tok = read_identifier_or_keyword(start_line, start_col);
        } else if (is_decimal_digit(c) || (c == '.' && is_decimal_digit(peek(1)))) {
            tok = read_number(start_line, start_col);
        } else if (c == '"' || c == '\'') {
            tok = read_string(c, start_line, start_col);
        } else if (c == '`') {
            tok = read_template_literal(start_line, start_col);
        } else if (c == '/' && regex_allowed_) {
            tok = read_regex_literal(start_line, start_col);
        } else {
            tok = read_punctuator(start_line, start_col);
        }
    }

    tok.newline_before = newline_before;
    update_regex_allowed(tok);
    return tok;
}

std::vector<Token> Lexer::tokenize_all() {
    std::vector<Token> tokens;
    for (;;) {
        Token tok = next();
        bool done = tok.type == TokenType::EndOfFile;
        tokens.push_back(std::move(tok));
        if (done) break;
    }
    return tokens;
}

Token Lexer::make_invalid(const std::string& message, int start_line, int start_col) {
    Token tok;
    tok.type = TokenType::Invalid;
    tok.line = start_line;
    tok.column = start_col;
    tok.error_message = message;
    return tok;
}

bool Lexer::read_unicode_escape(std::string& out) {
    if (peek() == '{') {
        advance();
        std::string hex;
        while (!at_end() && peek() != '}') hex += advance();
        if (peek() != '}') return false;
        advance();
        if (hex.empty()) return false;
        for (char c : hex) {
            if (!is_hex_digit(c)) return false;
        }
        append_utf8(out, std::strtoul(hex.c_str(), nullptr, 16));
        return true;
    }
    if (is_hex_digit(peek()) && is_hex_digit(peek(1)) && is_hex_digit(peek(2)) && is_hex_digit(peek(3))) {
        unsigned long code_point = 0;
        for (int i = 0; i < 4; i++) code_point = code_point * 16 + hex_digit_value(advance());
        append_utf8(out, code_point);
        return true;
    }
    return false;
}

void Lexer::read_escape_sequence(std::string& out, Token& tok) {
    // Assumes the leading backslash has already been consumed.
    if (at_end()) return;
    char esc = advance();

    if (esc >= '1' && esc <= '7') {
        // Legacy octal escape: up to 3 digits total starting 0-3, up to 2
        // digits total starting 4-7 (that rule keeps the value <= 0o377).
        std::string digits(1, esc);
        int max_more = (esc <= '3') ? 2 : 1;
        for (int i = 0; i < max_more && is_octal_digit(peek()); i++) digits += advance();
        int value = 0;
        for (char d : digits) value = value * 8 + (d - '0');
        out += static_cast<char>(value);
        tok.string_error = StringError::LegacyOctalEscape;
        return;
    }

    switch (esc) {
        case 'n': out += '\n'; return;
        case 't': out += '\t'; return;
        case 'r': out += '\r'; return;
        case 'b': out += '\b'; return;
        case 'f': out += '\f'; return;
        case 'v': out += '\v'; return;
        case '\\': out += '\\'; return;
        case '\'': out += '\''; return;
        case '"': out += '"'; return;
        case '`': out += '`'; return;
        case '$': out += '$'; return;
        case '\n': return;  // line continuation
        case '\r':
            if (peek() == '\n') advance();
            return;
        case '0':
            if (is_decimal_digit(peek())) {
                tok.type = TokenType::Invalid;
                tok.error_message = "'\\0' followed by a digit is not a supported escape";
            } else {
                out += '\0';
            }
            return;
        case 'x':
            if (is_hex_digit(peek()) && is_hex_digit(peek(1))) {
                int hi = hex_digit_value(advance());
                int lo = hex_digit_value(advance());
                out += static_cast<char>(hi * 16 + lo);
            } else {
                tok.type = TokenType::Invalid;
                tok.error_message = "malformed \\x escape";
            }
            return;
        case 'u':
            if (!read_unicode_escape(out)) {
                tok.type = TokenType::Invalid;
                tok.error_message = "malformed \\u escape";
            }
            return;
        default:
            out += esc;  // e.g. \q -> q
            return;
    }
}

Token Lexer::read_identifier_or_keyword(int start_line, int start_col) {
    size_t raw_start = pos_;
    std::string text;
    bool used_escape = false;

    auto consume_escape = [&]() -> bool {
        used_escape = true;
        advance();  // '\'
        advance();  // 'u'
        return read_unicode_escape(text);
    };

    bool ok = true;
    if (peek() == '\\') {
        ok = consume_escape();
    } else {
        text += advance();
    }

    while (ok) {
        if (peek() == '\\' && peek(1) == 'u') {
            ok = consume_escape();
        } else if (!at_end() && is_identifier_part(peek())) {
            text += advance();
        } else {
            break;
        }
    }

    Token tok;
    tok.line = start_line;
    tok.column = start_col;

    if (!ok) {
        tok.type = TokenType::Invalid;
        tok.error_message = "malformed unicode escape in identifier";
        tok.lexeme = source_.substr(raw_start, pos_ - raw_start);
        return tok;
    }

    tok.lexeme = text;
    if (reserved_words().count(text)) {
        // A reserved word spelled out via \u escape is a syntax error in
        // real JS (escapes cannot disguise a keyword as an identifier or
        // vice versa), so this is flagged rather than accepted as either.
        tok.type = used_escape ? TokenType::Invalid : TokenType::Keyword;
        if (used_escape) tok.error_message = "reserved word must not be written using an escape";
    } else {
        tok.type = TokenType::Identifier;
    }
    return tok;
}

Token Lexer::read_number(int start_line, int start_col) {
    size_t start = pos_;
    Token tok;
    tok.line = start_line;
    tok.column = start_col;
    tok.type = TokenType::NumericLiteral;

    // Consumes a run of digits (as classified by is_digit), allowing '_'
    // separators between digits. Flags a malformed separator rather than
    // silently accepting one at the start, end, or doubled up.
    auto consume_digits = [&](bool (*is_digit)(char)) {
        bool last_was_separator = false;
        bool any_digit = false;
        while (!at_end()) {
            char c = peek();
            if (is_digit(c)) {
                advance();
                any_digit = true;
                last_was_separator = false;
            } else if (c == '_') {
                if (!any_digit || last_was_separator) {
                    tok.numeric_error = NumericError::MalformedNumericSeparator;
                }
                advance();
                last_was_separator = true;
            } else {
                break;
            }
        }
        if (last_was_separator) tok.numeric_error = NumericError::MalformedNumericSeparator;
    };

    bool is_integer_only = true;
    int radix = 10;
    bool legacy_octal_branch = false;

    if (peek() == '0' && (peek(1) == 'x' || peek(1) == 'X')) {
        advance();
        advance();
        size_t digits_start = pos_;
        consume_digits(is_hex_digit);
        if (pos_ == digits_start) tok.type = TokenType::Invalid;
        radix = 16;
    } else if (peek() == '0' && (peek(1) == 'o' || peek(1) == 'O')) {
        advance();
        advance();
        size_t digits_start = pos_;
        consume_digits(is_octal_digit);
        if (pos_ == digits_start) tok.type = TokenType::Invalid;
        radix = 8;
    } else if (peek() == '0' && (peek(1) == 'b' || peek(1) == 'B')) {
        advance();
        advance();
        size_t digits_start = pos_;
        consume_digits(is_binary_digit);
        if (pos_ == digits_start) tok.type = TokenType::Invalid;
        radix = 2;
    } else if (peek() == '0' && is_decimal_digit(peek(1))) {
        // Legacy octal (all digits 0-7) or a "non-octal decimal integer"
        // (contains an 8 or 9). Both are strict-mode errors; this lexer
        // targets strict mode only, so both are flagged the same way.
        advance();
        consume_digits(is_decimal_digit);
        tok.numeric_error = NumericError::LegacyOctalInStrictContext;
        legacy_octal_branch = true;
    } else {
        consume_digits(is_decimal_digit);

        if (peek() == '.') {
            advance();
            is_integer_only = false;
            consume_digits(is_decimal_digit);
        }

        if (peek() == 'e' || peek() == 'E') {
            size_t exponent_start = pos_;
            advance();
            if (peek() == '+' || peek() == '-') advance();
            size_t exp_digits_start = pos_;
            consume_digits(is_decimal_digit);
            if (pos_ == exp_digits_start) {
                // 'e' not followed by digits: not a valid exponent. Back out
                // so the 'e' and anything after it is re-lexed as its own
                // token instead of silently swallowed.
                pos_ = exponent_start;
                line_ = start_line;
                column_ = start_col + static_cast<int>(exponent_start - start);
            } else {
                is_integer_only = false;
            }
        }
    }

    bool bigint_suffix = false;
    if (tok.type != TokenType::Invalid && is_integer_only && peek() == 'n' &&
        tok.numeric_error != NumericError::LegacyOctalInStrictContext) {
        advance();
        bigint_suffix = true;
    }

    if (tok.type != TokenType::Invalid && !at_end() &&
        (is_identifier_start(peek()) || is_decimal_digit(peek()))) {
        tok.type = TokenType::Invalid;
    }

    tok.lexeme = source_.substr(start, pos_ - start);
    tok.is_big_int = bigint_suffix;

    if (tok.type == TokenType::NumericLiteral) {
        if (radix != 10) {
            // Skip the two-character "0x"/"0o"/"0b" prefix explicitly rather
            // than relying on parse_integer_digits to ignore it: the 'b' in
            // a "0b" prefix is itself a valid hex digit, so leaving it in
            // would corrupt binary literals.
            tok.numeric_value = parse_integer_digits(tok.lexeme.substr(2), radix);
        } else if (legacy_octal_branch) {
            bool all_octal_digits = true;
            for (char c : tok.lexeme) {
                if (is_decimal_digit(c) && !is_octal_digit(c)) {
                    all_octal_digits = false;
                    break;
                }
            }
            tok.numeric_value = parse_integer_digits(tok.lexeme, all_octal_digits ? 8 : 10);
        } else {
            // strtod does not understand '_' separators and would stop
            // parsing at the first one, so they must be stripped first.
            std::string cleaned = tok.lexeme;
            cleaned.erase(std::remove(cleaned.begin(), cleaned.end(), '_'), cleaned.end());
            tok.numeric_value = std::strtod(cleaned.c_str(), nullptr);
        }
    }

    if (tok.error_message.empty() && tok.type == TokenType::Invalid) {
        tok.error_message = "malformed numeric literal";
    }

    return tok;
}

Token Lexer::read_string(char quote, int start_line, int start_col) {
    size_t start = pos_;
    advance();  // opening quote

    Token tok;
    tok.type = TokenType::StringLiteral;
    tok.line = start_line;
    tok.column = start_col;

    std::string value;
    bool terminated = false;

    while (!at_end()) {
        char c = peek();
        if (c == quote) {
            advance();
            terminated = true;
            break;
        }
        if (is_line_terminator(c)) break;  // unterminated: no raw newlines allowed

        if (c != '\\') {
            value += advance();
            continue;
        }

        advance();  // consume backslash
        if (at_end()) break;
        read_escape_sequence(value, tok);
    }

    if (!terminated) {
        tok.type = TokenType::Invalid;
        if (tok.error_message.empty()) tok.error_message = "unterminated string literal";
    }

    tok.lexeme = source_.substr(start, pos_ - start);
    tok.string_value = value;
    return tok;
}

Token Lexer::read_template_literal(int start_line, int start_col) {
    size_t start = pos_;
    advance();  // opening backtick

    Token tok;
    tok.type = TokenType::TemplateLiteral;
    tok.line = start_line;
    tok.column = start_col;

    std::string chunk;
    bool terminated = false;

    auto flush_chunk = [&]() {
        TemplatePart part;
        part.is_expression = false;
        part.text = chunk;
        tok.template_parts.push_back(std::move(part));
        chunk.clear();
    };

    while (!at_end()) {
        char c = peek();
        if (c == '`') {
            advance();
            terminated = true;
            break;
        }

        if (c == '$' && peek(1) == '{') {
            flush_chunk();
            advance();
            advance();  // consume '${'
            size_t expr_start = pos_;
            int depth = 0;
            bool expr_terminated = false;

            // Recursively reuse this same lexer to walk over the
            // substitution's tokens. Nested templates, strings, and
            // comments are each consumed atomically by next(), so their
            // internal braces never confuse this depth counter; only bare
            // '{' / '}' punctuators at this level count.
            while (!at_end()) {
                Token inner = next();
                if (inner.type == TokenType::EndOfFile) break;
                if (inner.type == TokenType::Invalid) {
                    tok.type = TokenType::Invalid;
                    tok.error_message = "invalid token inside template substitution: " + inner.error_message;
                    break;
                }
                if (inner.type == TokenType::Punctuator && inner.lexeme == "{") {
                    depth++;
                } else if (inner.type == TokenType::Punctuator && inner.lexeme == "}") {
                    if (depth == 0) {
                        expr_terminated = true;
                        break;
                    }
                    depth--;
                }
            }

            if (!expr_terminated) {
                if (tok.type != TokenType::Invalid) {
                    tok.type = TokenType::Invalid;
                    tok.error_message = "unterminated template substitution";
                }
                break;
            }

            size_t expr_end = pos_ - 1;  // the '}' that just closed it
            TemplatePart part;
            part.is_expression = true;
            part.text = source_.substr(expr_start, expr_end - expr_start);
            tok.template_parts.push_back(std::move(part));
            continue;
        }

        if (c == '\\') {
            advance();
            if (at_end()) break;
            read_escape_sequence(chunk, tok);
            continue;
        }

        chunk += advance();
    }

    if (terminated) {
        flush_chunk();
    } else if (tok.type != TokenType::Invalid) {
        tok.type = TokenType::Invalid;
        tok.error_message = "unterminated template literal";
    }

    tok.lexeme = source_.substr(start, pos_ - start);
    return tok;
}

Token Lexer::read_regex_literal(int start_line, int start_col) {
    size_t start = pos_;
    advance();  // opening '/'

    bool in_class = false;
    bool terminated = false;

    while (!at_end()) {
        char c = peek();
        if (is_line_terminator(c)) break;  // unterminated: no raw newlines allowed
        if (c == '\\') {
            advance();
            if (at_end() || is_line_terminator(peek())) break;
            advance();  // escaped char is part of the pattern verbatim
            continue;
        }
        if (c == '[') { in_class = true; advance(); continue; }
        if (c == ']') { in_class = false; advance(); continue; }
        if (c == '/' && !in_class) { advance(); terminated = true; break; }
        advance();
    }

    Token tok;
    tok.line = start_line;
    tok.column = start_col;

    if (!terminated) {
        tok.type = TokenType::Invalid;
        tok.error_message = "unterminated regular expression literal";
        tok.lexeme = source_.substr(start, pos_ - start);
        return tok;
    }

    size_t body_end = pos_;  // just after the closing '/'
    while (!at_end() && is_identifier_part(peek())) advance();

    tok.type = TokenType::RegexLiteral;
    tok.lexeme = source_.substr(start, pos_ - start);
    tok.regex_pattern = source_.substr(start + 1, (body_end - 1) - (start + 1));
    tok.regex_flags = source_.substr(body_end, pos_ - body_end);
    return tok;
}

Token Lexer::read_punctuator(int start_line, int start_col) {
    char c = advance();

    auto finish = [&](const char* text) {
        Token tok;
        tok.type = TokenType::Punctuator;
        tok.lexeme = text;
        tok.line = start_line;
        tok.column = start_col;
        return tok;
    };

    switch (c) {
        case '{': return finish("{");
        case '}': return finish("}");
        case '(': return finish("(");
        case ')': return finish(")");
        case '[': return finish("[");
        case ']': return finish("]");
        case ';': return finish(";");
        case ',': return finish(",");
        case ':': return finish(":");
        case '~': return finish("~");

        case '.':
            if (peek() == '.' && peek(1) == '.') {
                advance();
                advance();
                return finish("...");
            }
            return finish(".");

        case '?':
            if (peek() == '.' && !is_decimal_digit(peek(1))) {
                advance();
                return finish("?.");
            }
            if (peek() == '?') {
                advance();
                if (match('=')) return finish("?\?=");
                return finish("??");
            }
            return finish("?");

        case '=':
            if (peek() == '=') {
                advance();
                if (match('=')) return finish("===");
                return finish("==");
            }
            if (match('>')) return finish("=>");
            return finish("=");

        case '!':
            if (peek() == '=') {
                advance();
                if (match('=')) return finish("!==");
                return finish("!=");
            }
            return finish("!");

        case '<':
            if (peek() == '<') {
                advance();
                if (match('=')) return finish("<<=");
                return finish("<<");
            }
            if (match('=')) return finish("<=");
            return finish("<");

        case '>':
            if (peek() == '>') {
                advance();
                if (peek() == '>') {
                    advance();
                    if (match('=')) return finish(">>>=");
                    return finish(">>>");
                }
                if (match('=')) return finish(">>=");
                return finish(">>");
            }
            if (match('=')) return finish(">=");
            return finish(">");

        case '+':
            if (match('+')) return finish("++");
            if (match('=')) return finish("+=");
            return finish("+");

        case '-':
            if (match('-')) return finish("--");
            if (match('=')) return finish("-=");
            return finish("-");

        case '*':
            if (peek() == '*') {
                advance();
                if (match('=')) return finish("**=");
                return finish("**");
            }
            if (match('=')) return finish("*=");
            return finish("*");

        case '/':
            // Regex literals are intercepted in next() before reaching
            // here; a '/' that gets this far is always division or
            // divide-assign.
            if (match('=')) return finish("/=");
            return finish("/");

        case '%':
            if (match('=')) return finish("%=");
            return finish("%");

        case '&':
            if (peek() == '&') {
                advance();
                if (match('=')) return finish("&&=");
                return finish("&&");
            }
            if (match('=')) return finish("&=");
            return finish("&");

        case '|':
            if (peek() == '|') {
                advance();
                if (match('=')) return finish("||=");
                return finish("||");
            }
            if (match('=')) return finish("|=");
            return finish("|");

        case '^':
            if (match('=')) return finish("^=");
            return finish("^");

        default: {
            Token tok;
            tok.type = TokenType::Invalid;
            tok.lexeme = std::string(1, c);
            tok.line = start_line;
            tok.column = start_col;
            tok.error_message = "unexpected character";
            return tok;
        }
    }
}

}  // namespace archjs
