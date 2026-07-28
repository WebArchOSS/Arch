#pragma once

#include <string>
#include <vector>

#include "archjs/ast.h"
#include "archjs/lexer.h"

namespace archjs {

// Parses expressions and statements. See the class comment below for what's
// deliberately out of scope for now.
//
// Error handling is deliberately simple at this stage: on the first
// problem, had_error() becomes true and error_message() is set, and
// parsing makes a best effort to keep going (producing placeholder nodes,
// or forcing a token forward, where needed) rather than throwing or
// aborting. Callers should treat the resulting tree as unreliable once
// had_error() is true. Real recovery (panic-mode resynchronization at
// statement boundaries) is a possible future improvement; right now the
// only safety net is "if a statement consumed zero tokens, force one
// forward" (see token_count_), which exists purely to guarantee
// parse_program() terminates on malformed input, not to recover sensibly.
//
// Known out-of-scope gaps, not oversights:
//   - `new new Foo()` (nested `new` with no parens) is not supported;
//     `new (expr)()` and `new Foo.Bar()` both work correctly, since they
//     don't require it.
//   - Function expressions (`let f = function() {}`) are not supported at
//     all, named or anonymous: `function` is only recognized at statement
//     position, as a declaration. This also means object literal methods
//     and getters/setters (`{ foo() {} }`) aren't supported either.
//   - Tagged templates (`` tag`...` ``) are not supported.
//   - `super` is not recognized (relevant once classes exist).
//   - `this` is represented as Identifier("this") rather than a dedicated
//     ThisExpression node, as a simplification.
//   - Function parameters and variable declarators are plain identifiers
//     only: no destructuring patterns, default values, or rest parameters.
//   - No generator (`function*`) or async functions.
//   - No classes, and no import/export (modules).
class Parser {
public:
    explicit Parser(std::string source);

    // Parses a single expression, including the comma operator. Does not
    // require the rest of the input to be consumed; check at_end() if
    // that matters (parse_template_literal does exactly this for each
    // substitution).
    NodePtr parse_expression();

    // Parses a full program: statements until end of input.
    NodePtr parse_program();

    bool at_end() const;
    bool had_error() const { return had_error_; }
    const std::string& error_message() const { return error_message_; }

private:
    Lexer lexer_;
    Token current_;
    bool had_error_ = false;
    std::string error_message_;

    // Incremented on every advance(); used to detect a statement that
    // consumed zero tokens, so parse_program()/parse_block_statement()
    // don't spin forever on malformed input.
    long token_count_ = 0;

    // Suppresses treating a bare `in` as a binary operator, per the
    // ECMA-262 [In] grammar parameter: needed while parsing a classic
    // for-loop's init clause, so `for (a in b; c; d)` isn't misread as
    // for-in. Reset to false inside any nested (), [], or call-argument
    // list, since those contexts are unambiguous on their own.
    bool no_in_ = false;

    void advance();
    bool check_punct(const char* text) const;
    bool match_punct(const char* text);
    void expect_punct(const char* text, const char* context);
    void fail(const std::string& message);
    bool is_declaration_keyword() const;

    // Consumes a statement-terminating ';', or accepts one being
    // automatically inserted (current token is '}', end of input, or
    // preceded by a line terminator), or fails.
    void consume_semicolon(const char* context);

    NodePtr parse_assignment();
    NodePtr parse_conditional();
    NodePtr parse_binary(int min_precedence);
    NodePtr parse_unary();
    NodePtr parse_postfix();
    NodePtr parse_lhs_expression();
    NodePtr parse_new_expression();
    NodePtr parse_call_or_member(NodePtr base);
    NodePtr parse_member_only_chain(NodePtr base);
    NodePtr parse_primary();
    NodePtr parse_identifier_name();
    NodePtr parse_array_literal();
    NodePtr parse_object_literal();
    NodePtr parse_template_literal(const Token& tok);
    NodePtr parse_computed_property();  // the '[' ... ']' after '.', shared
                                         // by every computed-member call site
    std::vector<NodePtr> parse_arguments();

    NodePtr parse_statement();
    NodePtr parse_block_statement();
    NodePtr parse_expression_statement();
    NodePtr parse_variable_declaration();
    NodePtr parse_if_statement();
    NodePtr parse_while_statement();
    NodePtr parse_do_while_statement();
    NodePtr parse_for_statement();
    NodePtr parse_function_declaration();
    NodePtr parse_return_statement();
    NodePtr parse_break_statement();
    NodePtr parse_continue_statement();
    NodePtr parse_throw_statement();
    NodePtr parse_try_statement();
    NodePtr parse_switch_statement();
};

}  // namespace archjs
