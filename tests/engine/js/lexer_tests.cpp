#include "archjs/lexer.h"

#include <vector>

#include "micro_test.h"

using archjs::Lexer;
using archjs::NumericError;
using archjs::StringError;
using archjs::Token;
using archjs::TokenType;

namespace {

std::vector<Token> lex(const std::string& source) {
    Lexer lexer(source);
    return lexer.tokenize_all();
}

void test_identifiers_and_keywords() {
    auto tokens = lex("let x = function");
    REQUIRE_EQ(tokens.size(), size_t(5));  // let, x, =, function, EndOfFile

    // 'let' is a contextual keyword: this lexer emits it as Identifier and
    // leaves the special meaning to the parser.
    CHECK(tokens[0].type == TokenType::Identifier);
    CHECK_EQ(tokens[0].lexeme, "let");

    CHECK(tokens[1].type == TokenType::Identifier);
    CHECK_EQ(tokens[1].lexeme, "x");

    CHECK(tokens[2].type == TokenType::Punctuator);
    CHECK_EQ(tokens[2].lexeme, "=");

    // 'function' is a real reserved word.
    CHECK(tokens[3].type == TokenType::Keyword);
    CHECK_EQ(tokens[3].lexeme, "function");

    CHECK(tokens[4].type == TokenType::EndOfFile);
}

void test_dollar_and_underscore_identifiers() {
    auto tokens = lex("$el _private $_1");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[0].lexeme, "$el");
    CHECK_EQ(tokens[1].lexeme, "_private");
    CHECK_EQ(tokens[2].lexeme, "$_1");
}

void test_unicode_identifier_raw_bytes() {
    // 'e' with acute accent, encoded as UTF-8 (2 bytes, both >= 0x80). The
    // whole word should lex as a single Identifier, byte-range heuristic
    // and all; see the class comment in lexer.h for what this does and
    // does not guarantee.
    auto tokens = lex("caf\xc3\xa9 + 1");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK(tokens[0].type == TokenType::Identifier);
    CHECK_EQ(tokens[0].lexeme, "caf\xc3\xa9");
}

void test_identifier_unicode_escape() {
    // \u0041 decodes to 'A'; the rest is plain text, so this identifier is
    // "Abc". lexeme holds the decoded name, not the raw escaped source.
    auto tokens = lex("\\u0041bc + 1");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK(tokens[0].type == TokenType::Identifier);
    CHECK_EQ(tokens[0].lexeme, "Abc");
}

void test_reserved_word_via_escape_is_invalid() {
    // \u0069 decodes to 'i', giving "if" character-for-character, but a
    // keyword spelled out through an escape is a syntax error, not a
    // disguised identifier or a recognized keyword.
    auto tokens = lex("\\u0069f (x)");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_integer_and_float_literals() {
    auto tokens = lex("0 42 3.14 .5 10.");
    REQUIRE_EQ(tokens.size(), size_t(6));
    for (int i = 0; i < 5; i++) CHECK(tokens[i].type == TokenType::NumericLiteral);

    CHECK_EQ(tokens[0].numeric_value, 0.0);
    CHECK_EQ(tokens[1].numeric_value, 42.0);
    CHECK_EQ(tokens[2].numeric_value, 3.14);
    CHECK_EQ(tokens[3].numeric_value, 0.5);
    CHECK_EQ(tokens[4].numeric_value, 10.0);
}

void test_radix_literals() {
    auto tokens = lex("0x1F 0o17 0b101");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK(tokens[0].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[0].numeric_value, 31.0);
    CHECK(tokens[1].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[1].numeric_value, 15.0);
    CHECK(tokens[2].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[2].numeric_value, 5.0);
}

void test_numeric_separators() {
    auto ok = lex("1_000_000");
    REQUIRE_EQ(ok.size(), size_t(2));
    CHECK(ok[0].numeric_error == NumericError::None);
    CHECK_EQ(ok[0].numeric_value, 1000000.0);

    auto trailing = lex("1_");
    REQUIRE_EQ(trailing.size() >= size_t(1), true);
    CHECK(trailing[0].numeric_error == NumericError::MalformedNumericSeparator);

    auto doubled = lex("1__000");
    REQUIRE_EQ(doubled.size() >= size_t(1), true);
    CHECK(doubled[0].numeric_error == NumericError::MalformedNumericSeparator);
}

void test_exponent_literals() {
    auto tokens = lex("1e3 2.5e-2 1E+1");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[0].numeric_value, 1000.0);
    CHECK_EQ(tokens[1].numeric_value, 0.025);
    CHECK_EQ(tokens[2].numeric_value, 10.0);
}

void test_bigint_suffix() {
    auto tokens = lex("123n 0x1Fn");
    REQUIRE_EQ(tokens.size(), size_t(3));
    CHECK(tokens[0].is_big_int);
    CHECK_EQ(tokens[0].lexeme, "123n");
    CHECK(tokens[1].is_big_int);

    auto bad = lex("1.5n");
    REQUIRE_EQ(bad.size() >= size_t(1), true);
    CHECK(bad[0].type == TokenType::Invalid);
}

void test_legacy_octal_flagged() {
    auto tokens = lex("0755");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::NumericLiteral);
    CHECK(tokens[0].numeric_error == NumericError::LegacyOctalInStrictContext);
    CHECK_EQ(tokens[0].numeric_value, 493.0);  // 0755 read as octal

    auto non_octal = lex("0789");
    REQUIRE_EQ(non_octal.size() >= size_t(1), true);
    CHECK(non_octal[0].numeric_error == NumericError::LegacyOctalInStrictContext);
    CHECK_EQ(non_octal[0].numeric_value, 789.0);  // has an 8/9, read as decimal
}

void test_number_immediately_followed_by_identifier_is_invalid() {
    auto tokens = lex("3abc");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_string_literals_basic() {
    auto tokens = lex(R"("hello" 'world')");
    REQUIRE_EQ(tokens.size(), size_t(3));
    CHECK(tokens[0].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[0].string_value, "hello");
    CHECK(tokens[1].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[1].string_value, "world");
}

void test_string_escapes() {
    auto tokens = lex(R"("line1\nline2\t\u0041\x42")");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[0].string_value, "line1\nline2\tAB");
}

void test_string_unterminated() {
    auto tokens = lex("\"no closing quote");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_string_legacy_octal_escape_decoded() {
    // Legacy octal escapes are now decoded (like numeric legacy octal
    // literals), with a flag on the token, rather than rejected outright.
    // \101 (octal) is 65 decimal, 'A'.
    auto tokens = lex(R"("\101")");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[0].string_value, "A");
    CHECK(tokens[0].string_error == StringError::LegacyOctalEscape);

    // \0 not followed by a digit is just NUL, not a legacy octal escape.
    auto nul = lex("\"\\0\"");
    REQUIRE_EQ(nul.size() >= size_t(1), true);
    CHECK(nul[0].string_error == StringError::None);
    CHECK_EQ(nul[0].string_value, std::string(1, '\0'));
}

void test_template_literal_no_substitution() {
    auto tokens = lex("`hello world`");
    REQUIRE_EQ(tokens.size(), size_t(2));
    REQUIRE_EQ(tokens[0].type == TokenType::TemplateLiteral, true);
    REQUIRE_EQ(tokens[0].template_parts.size(), size_t(1));
    CHECK(!tokens[0].template_parts[0].is_expression);
    CHECK_EQ(tokens[0].template_parts[0].text, "hello world");
}

void test_template_literal_single_substitution() {
    auto tokens = lex("`hello ${name}!`");
    REQUIRE_EQ(tokens.size(), size_t(2));
    const auto& parts = tokens[0].template_parts;
    REQUIRE_EQ(parts.size(), size_t(3));
    CHECK(!parts[0].is_expression);
    CHECK_EQ(parts[0].text, "hello ");
    CHECK(parts[1].is_expression);
    CHECK_EQ(parts[1].text, "name");
    CHECK(!parts[2].is_expression);
    CHECK_EQ(parts[2].text, "!");
}

void test_template_literal_multiple_substitutions() {
    auto tokens = lex("`${a}-${b}`");
    const auto& parts = tokens[0].template_parts;
    // A template with N substitutions always has N+1 chunks around them,
    // even when a chunk is empty: chunk, expr, chunk, expr, chunk.
    REQUIRE_EQ(parts.size(), size_t(5));
    CHECK(!parts[0].is_expression);
    CHECK_EQ(parts[0].text, "");
    CHECK(parts[1].is_expression);
    CHECK_EQ(parts[1].text, "a");
    CHECK(!parts[2].is_expression);
    CHECK_EQ(parts[2].text, "-");
    CHECK(parts[3].is_expression);
    CHECK_EQ(parts[3].text, "b");
    CHECK(!parts[4].is_expression);
    CHECK_EQ(parts[4].text, "");
}

void test_template_literal_nested_braces_in_substitution() {
    // An object literal inside the substitution has its own '{' and '}';
    // the depth counter must not mistake the inner '}' for the end of the
    // substitution. Empty leading/trailing chunks still flank it.
    auto tokens = lex("`${ ({a: 1}) }`");
    const auto& parts = tokens[0].template_parts;
    REQUIRE_EQ(parts.size(), size_t(3));
    CHECK_EQ(parts[0].text, "");
    CHECK(parts[1].is_expression);
    CHECK_EQ(parts[1].text, " ({a: 1}) ");
    CHECK_EQ(parts[2].text, "");
}

void test_template_literal_string_with_brace_in_substitution() {
    // A string literal inside the substitution contains a '}'; it must be
    // skipped as part of that string token, not read as a bare punctuator.
    auto tokens = lex("`${ f(\"}\") }`");
    const auto& parts = tokens[0].template_parts;
    REQUIRE_EQ(parts.size(), size_t(3));
    CHECK(parts[1].is_expression);
    CHECK_EQ(parts[1].text, " f(\"}\") ");
}

void test_template_literal_nested_template_in_substitution() {
    // A nested template literal inside the substitution has its own
    // ${...}, and its own braces, which must not leak into the outer
    // depth count either.
    auto tokens = lex("`outer ${ `inner ${x}` } done`");
    const auto& parts = tokens[0].template_parts;
    REQUIRE_EQ(parts.size(), size_t(3));
    CHECK_EQ(parts[0].text, "outer ");
    CHECK(parts[1].is_expression);
    CHECK_EQ(parts[1].text, " `inner ${x}` ");
    CHECK(!parts[2].is_expression);
    CHECK_EQ(parts[2].text, " done");
}

void test_template_literal_unterminated_substitution() {
    auto tokens = lex("`hello ${ name`");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_regex_literal_basic() {
    auto tokens = lex("/foo/gi");
    REQUIRE_EQ(tokens.size(), size_t(2));
    CHECK(tokens[0].type == TokenType::RegexLiteral);
    CHECK_EQ(tokens[0].regex_pattern, "foo");
    CHECK_EQ(tokens[0].regex_flags, "gi");
}

void test_regex_literal_character_class_with_slash() {
    // A '/' inside a character class must not end the regex early.
    auto tokens = lex("/[a/b]/");
    REQUIRE_EQ(tokens.size(), size_t(2));
    CHECK(tokens[0].type == TokenType::RegexLiteral);
    CHECK_EQ(tokens[0].regex_pattern, "[a/b]");
}

void test_regex_literal_escaped_slash() {
    auto tokens = lex("/a\\/b/");
    REQUIRE_EQ(tokens.size(), size_t(2));
    CHECK(tokens[0].type == TokenType::RegexLiteral);
    CHECK_EQ(tokens[0].regex_pattern, "a\\/b");
}

void test_regex_vs_divide_after_identifier() {
    // After an identifier, '/' is division: this reads as 4 tokens, not a
    // regex literal starting at the first '/'.
    auto tokens = lex("a / b");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK(tokens[1].type == TokenType::Punctuator);
    CHECK_EQ(tokens[1].lexeme, "/");
}

void test_regex_vs_divide_after_number() {
    auto tokens = lex("6 / 2");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[1].lexeme, "/");
}

void test_regex_allowed_after_return_and_operators() {
    auto tokens = lex("return /foo/;");
    REQUIRE_EQ(tokens.size(), size_t(4));  // return, regex, ;, EndOfFile
    CHECK(tokens[1].type == TokenType::RegexLiteral);

    auto after_paren = lex("(/foo/)");
    REQUIRE_EQ(after_paren.size(), size_t(4));
    CHECK(after_paren[1].type == TokenType::RegexLiteral);
}

void test_regex_not_allowed_after_value_like_keyword() {
    // 'this' is a value; '/' right after it is division, not a regex.
    auto tokens = lex("this / 2");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[1].lexeme, "/");
}

void test_regex_unterminated() {
    auto tokens = lex("/abc");
    REQUIRE_EQ(tokens.size() >= size_t(1), true);
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_punctuators_maximal_munch() {
    auto tokens = lex("=== !== >>>= ?\?= ?. ... =>");
    std::vector<std::string> expected = {"===", "!==", ">>>=", "?\?=", "?.", "...", "=>"};
    REQUIRE_EQ(tokens.size(), expected.size() + 1);
    for (size_t i = 0; i < expected.size(); i++) {
        CHECK(tokens[i].type == TokenType::Punctuator);
        CHECK_EQ(tokens[i].lexeme, expected[i]);
    }
}

void test_optional_chaining_vs_ternary_with_number() {
    // `a ? .5 : b` must not be misread as `a`, `?.`, `5`, `:`, `b`.
    auto tokens = lex("a ? .5 : b");
    REQUIRE_EQ(tokens.size(), size_t(6));
    CHECK_EQ(tokens[1].lexeme, "?");
    CHECK(tokens[2].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[2].numeric_value, 0.5);
}

void test_comments_are_skipped() {
    auto tokens = lex("a // trailing comment\nb /* block */ c");
    REQUIRE_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[0].lexeme, "a");
    CHECK_EQ(tokens[1].lexeme, "b");
    CHECK_EQ(tokens[2].lexeme, "c");
}

void test_unterminated_block_comment() {
    auto tokens = lex("a /* never closed");
    // "a", then an Invalid token for the unterminated comment, then
    // EndOfFile: the Invalid token is not itself treated as end of input.
    REQUIRE_EQ(tokens.size(), size_t(3));
    CHECK_EQ(tokens[0].lexeme, "a");
    CHECK(tokens[1].type == TokenType::Invalid);
    CHECK(tokens[2].type == TokenType::EndOfFile);
}

void test_newline_before_tracking() {
    auto tokens = lex("a\nb");
    REQUIRE_EQ(tokens.size() >= size_t(2), true);
    CHECK(!tokens[0].newline_before);
    CHECK(tokens[1].newline_before);
}

void test_small_real_snippet() {
    auto tokens = lex("function add(a, b) { return a + b; }");
    std::vector<std::string> expected_lexemes = {
        "function", "add", "(", "a", ",", "b", ")", "{",
        "return",   "a",   "+", "b", ";", "}",
    };
    REQUIRE_EQ(tokens.size(), expected_lexemes.size() + 1);
    for (size_t i = 0; i < expected_lexemes.size(); i++) {
        CHECK_EQ(tokens[i].lexeme, expected_lexemes[i]);
    }
}

void test_snippet_with_regex_and_division_mixed() {
    // A slightly more real-world mix: division after an identifier, and a
    // regex literal in an argument position (after '(', which expects an
    // expression).
    auto tokens = lex("total = count / 2; match(/[0-9]+/);");
    std::vector<std::string> expected_lexemes = {
        "total", "=", "count", "/", "2", ";",
        "match", "(",
    };
    REQUIRE_EQ(tokens.size() >= expected_lexemes.size() + 1, true);
    for (size_t i = 0; i < expected_lexemes.size(); i++) {
        CHECK_EQ(tokens[i].lexeme, expected_lexemes[i]);
    }
    CHECK(tokens[expected_lexemes.size()].type == TokenType::RegexLiteral);
    CHECK_EQ(tokens[expected_lexemes.size()].regex_pattern, "[0-9]+");
}

}  // namespace

int main() {
    RUN_TEST(test_identifiers_and_keywords);
    RUN_TEST(test_dollar_and_underscore_identifiers);
    RUN_TEST(test_unicode_identifier_raw_bytes);
    RUN_TEST(test_identifier_unicode_escape);
    RUN_TEST(test_reserved_word_via_escape_is_invalid);
    RUN_TEST(test_integer_and_float_literals);
    RUN_TEST(test_radix_literals);
    RUN_TEST(test_numeric_separators);
    RUN_TEST(test_exponent_literals);
    RUN_TEST(test_bigint_suffix);
    RUN_TEST(test_legacy_octal_flagged);
    RUN_TEST(test_number_immediately_followed_by_identifier_is_invalid);
    RUN_TEST(test_string_literals_basic);
    RUN_TEST(test_string_escapes);
    RUN_TEST(test_string_unterminated);
    RUN_TEST(test_string_legacy_octal_escape_decoded);
    RUN_TEST(test_template_literal_no_substitution);
    RUN_TEST(test_template_literal_single_substitution);
    RUN_TEST(test_template_literal_multiple_substitutions);
    RUN_TEST(test_template_literal_nested_braces_in_substitution);
    RUN_TEST(test_template_literal_string_with_brace_in_substitution);
    RUN_TEST(test_template_literal_nested_template_in_substitution);
    RUN_TEST(test_template_literal_unterminated_substitution);
    RUN_TEST(test_regex_literal_basic);
    RUN_TEST(test_regex_literal_character_class_with_slash);
    RUN_TEST(test_regex_literal_escaped_slash);
    RUN_TEST(test_regex_vs_divide_after_identifier);
    RUN_TEST(test_regex_vs_divide_after_number);
    RUN_TEST(test_regex_allowed_after_return_and_operators);
    RUN_TEST(test_regex_not_allowed_after_value_like_keyword);
    RUN_TEST(test_regex_unterminated);
    RUN_TEST(test_punctuators_maximal_munch);
    RUN_TEST(test_optional_chaining_vs_ternary_with_number);
    RUN_TEST(test_comments_are_skipped);
    RUN_TEST(test_unterminated_block_comment);
    RUN_TEST(test_newline_before_tracking);
    RUN_TEST(test_small_real_snippet);
    RUN_TEST(test_snippet_with_regex_and_division_mixed);

    int failures = archjs::testing::failure_count();
    if (failures == 0) {
        std::fprintf(stderr, "All tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
