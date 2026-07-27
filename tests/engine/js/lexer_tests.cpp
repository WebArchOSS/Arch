#include "archjs/lexer.h"

#include <vector>

#include "micro_test.h"

using archjs::Lexer;
using archjs::NumericError;
using archjs::Token;
using archjs::TokenType;

namespace {

std::vector<Token> lex(const std::string& source) {
    Lexer lexer(source);
    return lexer.tokenize_all();
}

void test_identifiers_and_keywords() {
    auto tokens = lex("let x = function");
    CHECK_EQ(tokens.size(), size_t(5));  // let, x, =, function, EndOfFile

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
    CHECK_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[0].lexeme, "$el");
    CHECK_EQ(tokens[1].lexeme, "_private");
    CHECK_EQ(tokens[2].lexeme, "$_1");
}

void test_integer_and_float_literals() {
    auto tokens = lex("0 42 3.14 .5 10.");
    CHECK_EQ(tokens.size(), size_t(6));
    for (int i = 0; i < 5; i++) CHECK(tokens[i].type == TokenType::NumericLiteral);

    CHECK_EQ(tokens[0].numeric_value, 0.0);
    CHECK_EQ(tokens[1].numeric_value, 42.0);
    CHECK_EQ(tokens[2].numeric_value, 3.14);
    CHECK_EQ(tokens[3].numeric_value, 0.5);
    CHECK_EQ(tokens[4].numeric_value, 10.0);
}

void test_radix_literals() {
    auto tokens = lex("0x1F 0o17 0b101");
    CHECK_EQ(tokens.size(), size_t(4));
    CHECK(tokens[0].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[0].numeric_value, 31.0);
    CHECK(tokens[1].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[1].numeric_value, 15.0);
    CHECK(tokens[2].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[2].numeric_value, 5.0);
}

void test_numeric_separators() {
    auto ok = lex("1_000_000");
    CHECK_EQ(ok.size(), size_t(2));
    CHECK(ok[0].numeric_error == NumericError::None);
    CHECK_EQ(ok[0].numeric_value, 1000000.0);

    auto trailing = lex("1_");
    CHECK(trailing[0].numeric_error == NumericError::MalformedNumericSeparator);

    auto doubled = lex("1__000");
    CHECK(doubled[0].numeric_error == NumericError::MalformedNumericSeparator);
}

void test_exponent_literals() {
    auto tokens = lex("1e3 2.5e-2 1E+1");
    CHECK_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[0].numeric_value, 1000.0);
    CHECK_EQ(tokens[1].numeric_value, 0.025);
    CHECK_EQ(tokens[2].numeric_value, 10.0);
}

void test_bigint_suffix() {
    auto tokens = lex("123n 0x1Fn");
    CHECK_EQ(tokens.size(), size_t(3));
    CHECK(tokens[0].is_big_int);
    CHECK_EQ(tokens[0].lexeme, "123n");
    CHECK(tokens[1].is_big_int);

    // A BigInt suffix on a float is invalid.
    auto bad = lex("1.5n");
    CHECK(bad[0].type == TokenType::Invalid);
}

void test_legacy_octal_flagged() {
    auto tokens = lex("0755");
    CHECK(tokens[0].type == TokenType::NumericLiteral);
    CHECK(tokens[0].numeric_error == NumericError::LegacyOctalInStrictContext);
    CHECK_EQ(tokens[0].numeric_value, 493.0);  // 0755 read as octal

    auto non_octal = lex("0789");
    CHECK(non_octal[0].numeric_error == NumericError::LegacyOctalInStrictContext);
    CHECK_EQ(non_octal[0].numeric_value, 789.0);  // has an 8/9, read as decimal
}

void test_number_immediately_followed_by_identifier_is_invalid() {
    auto tokens = lex("3abc");
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_string_literals_basic() {
    auto tokens = lex(R"("hello" 'world')");
    CHECK_EQ(tokens.size(), size_t(3));
    CHECK(tokens[0].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[0].string_value, "hello");
    CHECK(tokens[1].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[1].string_value, "world");
}

void test_string_escapes() {
    auto tokens = lex(R"("line1\nline2\t\u0041\x42")");
    CHECK(tokens[0].type == TokenType::StringLiteral);
    CHECK_EQ(tokens[0].string_value, "line1\nline2\tAB");
}

void test_string_unterminated() {
    auto tokens = lex("\"no closing quote");
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_string_legacy_octal_escape_rejected() {
    auto tokens = lex(R"("\1")");
    CHECK(tokens[0].type == TokenType::Invalid);
}

void test_template_literal_flat() {
    auto tokens = lex("`hello ${name}!`");
    CHECK_EQ(tokens.size(), size_t(2));
    CHECK(tokens[0].type == TokenType::TemplateLiteral);
    CHECK_EQ(tokens[0].string_value, "hello ${name}!");
}

void test_punctuators_maximal_munch() {
    auto tokens = lex("=== !== >>>= ?\?= ?. ... =>");
    std::vector<std::string> expected = {"===", "!==", ">>>=", "?\?=", "?.", "...", "=>"};
    CHECK_EQ(tokens.size(), expected.size() + 1);
    for (size_t i = 0; i < expected.size(); i++) {
        CHECK(tokens[i].type == TokenType::Punctuator);
        CHECK_EQ(tokens[i].lexeme, expected[i]);
    }
}

void test_optional_chaining_vs_ternary_with_number() {
    // `a ? .5 : b` must not be misread as `a`, `?.`, `5`, `:`, `b`.
    auto tokens = lex("a ? .5 : b");
    CHECK_EQ(tokens.size(), size_t(6));
    CHECK_EQ(tokens[1].lexeme, "?");
    CHECK(tokens[2].type == TokenType::NumericLiteral);
    CHECK_EQ(tokens[2].numeric_value, 0.5);
}

void test_comments_are_skipped() {
    auto tokens = lex("a // trailing comment\nb /* block */ c");
    CHECK_EQ(tokens.size(), size_t(4));
    CHECK_EQ(tokens[0].lexeme, "a");
    CHECK_EQ(tokens[1].lexeme, "b");
    CHECK_EQ(tokens[2].lexeme, "c");
}

void test_unterminated_block_comment() {
    auto tokens = lex("a /* never closed");
    // "a", then an Invalid token for the unterminated comment, then
    // EndOfFile: the Invalid token is not itself treated as end of input.
    CHECK_EQ(tokens.size(), size_t(3));
    CHECK_EQ(tokens[0].lexeme, "a");
    CHECK(tokens[1].type == TokenType::Invalid);
    CHECK(tokens[2].type == TokenType::EndOfFile);
}

void test_newline_before_tracking() {
    auto tokens = lex("a\nb");
    CHECK(!tokens[0].newline_before);
    CHECK(tokens[1].newline_before);
}

void test_regex_is_a_known_gap() {
    // Documented limitation: `/x/g` lexes as division-ish punctuators and
    // identifiers, not as a single regex literal. This test exists so that
    // if regex support is added later, someone updates this test instead of
    // being surprised by the change.
    auto tokens = lex("/x/g");
    CHECK_EQ(tokens.size(), size_t(5));  // /, x, /, g, EndOfFile
    CHECK_EQ(tokens[0].lexeme, "/");
    CHECK_EQ(tokens[1].lexeme, "x");
    CHECK_EQ(tokens[2].lexeme, "/");
    CHECK_EQ(tokens[3].lexeme, "g");
}

void test_small_real_snippet() {
    auto tokens = lex("function add(a, b) { return a + b; }");
    std::vector<std::string> expected_lexemes = {
        "function", "add", "(", "a", ",", "b", ")", "{",
        "return",   "a",   "+", "b", ";", "}",
    };
    CHECK_EQ(tokens.size(), expected_lexemes.size() + 1);
    for (size_t i = 0; i < expected_lexemes.size(); i++) {
        CHECK_EQ(tokens[i].lexeme, expected_lexemes[i]);
    }
}

}  // namespace

int main() {
    RUN_TEST(test_identifiers_and_keywords);
    RUN_TEST(test_dollar_and_underscore_identifiers);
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
    RUN_TEST(test_string_legacy_octal_escape_rejected);
    RUN_TEST(test_template_literal_flat);
    RUN_TEST(test_punctuators_maximal_munch);
    RUN_TEST(test_optional_chaining_vs_ternary_with_number);
    RUN_TEST(test_comments_are_skipped);
    RUN_TEST(test_unterminated_block_comment);
    RUN_TEST(test_newline_before_tracking);
    RUN_TEST(test_regex_is_a_known_gap);
    RUN_TEST(test_small_real_snippet);

    int failures = archjs::testing::failure_count();
    if (failures == 0) {
        std::fprintf(stderr, "All tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
