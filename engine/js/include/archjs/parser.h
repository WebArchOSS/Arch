#pragma once

#include <string>
#include <vector>

#include "archjs/ast.h"
#include "archjs/lexer.h"

namespace archjs {

// Parses expressions only, for now. Statements, function/class bodies, and
// destructuring patterns are a separate follow-up piece; see the class
// comment for what's deliberately out of scope in the meantime.
//
// Error handling is deliberately simple at this stage: on the first
// problem, had_error() becomes true and error_message() is set, and
// parsing makes a best effort to keep going (producing placeholder nodes
// where needed) rather than throwing or aborting. Callers should treat the
// resulting tree as unreliable once had_error() is true. Real recovery
// (panic-mode resynchronization) is left for when statement parsing
// exists and there are statement boundaries to resynchronize on.
//
// Known out-of-scope gaps, not oversights:
//   - `new new Foo()` (nested `new` with no parens) is not supported;
//     `new (expr)()` and `new Foo.Bar()` both work correctly, since they
//     don't require it.
//   - Object literal methods and getters/setters (`{ foo() {} }`) are not
//     supported, since they need statement/function-body parsing.
//   - Tagged templates (`` tag`...` ``) are not supported.
//   - `super` is not recognized (relevant once classes exist).
//   - `this` is represented as Identifier("this") rather than a dedicated
//     ThisExpression node, as a simplification.
class Parser {
public:
    explicit Parser(std::string source);

    // Parses a single expression, including the comma operator. Does not
    // require the rest of the input to be consumed; check at_end() if
    // that matters (parse_template_literal does exactly this for each
    // substitution).
    NodePtr parse_expression();

    bool at_end() const;
    bool had_error() const { return had_error_; }
    const std::string& error_message() const { return error_message_; }

private:
    Lexer lexer_;
    Token current_;
    bool had_error_ = false;
    std::string error_message_;

    void advance();
    bool check_punct(const char* text) const;
    bool match_punct(const char* text);
    void expect_punct(const char* text, const char* context);
    void fail(const std::string& message);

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
    std::vector<NodePtr> parse_arguments();
};

}  // namespace archjs
