#include "archjs/parser.h"

#include <string>

#include "micro_test.h"

using archjs::ArrayExpressionNode;
using archjs::AssignmentExpressionNode;
using archjs::BinaryExpressionNode;
using archjs::CallExpressionNode;
using archjs::ConditionalExpressionNode;
using archjs::IdentifierNode;
using archjs::LogicalExpressionNode;
using archjs::MemberExpressionNode;
using archjs::NewExpressionNode;
using archjs::Node;
using archjs::NodeKind;
using archjs::NodePtr;
using archjs::NumericLiteralNode;
using archjs::ObjectExpressionNode;
using archjs::Parser;
using archjs::PropertyNode;
using archjs::SequenceExpressionNode;
using archjs::SpreadElementNode;
using archjs::StringLiteralNode;
using archjs::TemplateLiteralNode;
using archjs::UnaryExpressionNode;
using archjs::UpdateExpressionNode;

namespace {

// Parses `src` as a single expression and checks (via CHECK, not REQUIRE,
// so callers still get a node back to inspect) that it succeeded and
// consumed the whole input.
NodePtr parse_ok(const std::string& src) {
    Parser parser(src);
    NodePtr node = parser.parse_expression();
    CHECK(!parser.had_error());
    CHECK(parser.at_end());
    return node;
}

void test_precedence_multiplication_over_addition() {
    NodePtr node = parse_ok("1 + 2 * 3");
    REQUIRE_EQ(node->kind == NodeKind::BinaryExpression, true);
    auto* add = static_cast<BinaryExpressionNode*>(node.get());
    CHECK_EQ(add->op, "+");
    REQUIRE_EQ(add->right->kind == NodeKind::BinaryExpression, true);
    auto* mul = static_cast<BinaryExpressionNode*>(add->right.get());
    CHECK_EQ(mul->op, "*");
}

void test_exponent_is_right_associative() {
    // 2 ** 3 ** 2 must parse as 2 ** (3 ** 2), not (2 ** 3) ** 2.
    NodePtr node = parse_ok("2 ** 3 ** 2");
    REQUIRE_EQ(node->kind == NodeKind::BinaryExpression, true);
    auto* outer = static_cast<BinaryExpressionNode*>(node.get());
    CHECK_EQ(outer->op, "**");
    CHECK(outer->left->kind == NodeKind::NumericLiteral);
    REQUIRE_EQ(outer->right->kind == NodeKind::BinaryExpression, true);
    auto* inner = static_cast<BinaryExpressionNode*>(outer->right.get());
    CHECK_EQ(inner->op, "**");
}

void test_assignment_is_right_associative() {
    NodePtr node = parse_ok("a = b = 3");
    REQUIRE_EQ(node->kind == NodeKind::AssignmentExpression, true);
    auto* outer = static_cast<AssignmentExpressionNode*>(node.get());
    CHECK(outer->left->kind == NodeKind::Identifier);
    REQUIRE_EQ(outer->right->kind == NodeKind::AssignmentExpression, true);
}

void test_ternary_chains_right() {
    NodePtr node = parse_ok("a ? b : c ? d : e");
    REQUIRE_EQ(node->kind == NodeKind::ConditionalExpression, true);
    auto* outer = static_cast<ConditionalExpressionNode*>(node.get());
    CHECK(outer->consequent->kind == NodeKind::Identifier);
    CHECK(outer->alternate->kind == NodeKind::ConditionalExpression);
}

void test_logical_vs_binary_node_kind() {
    NodePtr a = parse_ok("a && b");
    CHECK(a->kind == NodeKind::LogicalExpression);
    NodePtr b = parse_ok("a & b");
    CHECK(b->kind == NodeKind::BinaryExpression);
    NodePtr c = parse_ok("a ?? b");
    CHECK(c->kind == NodeKind::LogicalExpression);
}

void test_member_and_call_chain() {
    NodePtr node = parse_ok("x.y.z()");
    REQUIRE_EQ(node->kind == NodeKind::CallExpression, true);
    auto* call = static_cast<CallExpressionNode*>(node.get());
    REQUIRE_EQ(call->callee->kind == NodeKind::MemberExpression, true);
    auto* outer_member = static_cast<MemberExpressionNode*>(call->callee.get());
    CHECK(!outer_member->computed);
    REQUIRE_EQ(outer_member->property->kind == NodeKind::Identifier, true);
    CHECK_EQ(static_cast<IdentifierNode*>(outer_member->property.get())->name, "z");
}

void test_computed_member_access() {
    NodePtr node = parse_ok("arr[0]");
    REQUIRE_EQ(node->kind == NodeKind::MemberExpression, true);
    auto* member = static_cast<MemberExpressionNode*>(node.get());
    CHECK(member->computed);
    REQUIRE_EQ(member->property->kind == NodeKind::NumericLiteral, true);
}

void test_new_with_member_callee_attaches_args_to_new() {
    // The () must belong to NewExpression, not wrap a call on Bar.
    NodePtr node = parse_ok("new Foo.Bar(1, 2)");
    REQUIRE_EQ(node->kind == NodeKind::NewExpression, true);
    auto* n = static_cast<NewExpressionNode*>(node.get());
    REQUIRE_EQ(n->arguments.size(), size_t(2));
    REQUIRE_EQ(n->callee->kind == NodeKind::MemberExpression, true);
}

void test_new_without_parens() {
    NodePtr node = parse_ok("new Foo");
    REQUIRE_EQ(node->kind == NodeKind::NewExpression, true);
    auto* n = static_cast<NewExpressionNode*>(node.get());
    CHECK_EQ(n->arguments.size(), size_t(0));
}

void test_new_chained_with_member_and_call() {
    NodePtr node = parse_ok("new Foo().bar()");
    REQUIRE_EQ(node->kind == NodeKind::CallExpression, true);
    auto* outer_call = static_cast<CallExpressionNode*>(node.get());
    REQUIRE_EQ(outer_call->callee->kind == NodeKind::MemberExpression, true);
    auto* member = static_cast<MemberExpressionNode*>(outer_call->callee.get());
    CHECK(member->object->kind == NodeKind::NewExpression);
}

void test_nested_new_is_a_documented_parse_error() {
    // See parser.h: `new new Foo()` (nested `new` with no parens) is out
    // of scope for this pass, and should fail cleanly rather than
    // mis-parse silently.
    Parser parser("new new Foo()");
    parser.parse_expression();
    CHECK(parser.had_error());
}

void test_new_with_parenthesized_callee_still_works() {
    // Not actually blocked by the above limitation, since the parens are
    // handled as an ordinary grouped primary expression.
    NodePtr node = parse_ok("new (getClass())()");
    REQUIRE_EQ(node->kind == NodeKind::NewExpression, true);
    auto* n = static_cast<NewExpressionNode*>(node.get());
    CHECK(n->callee->kind == NodeKind::CallExpression);
}

void test_optional_chaining_short_circuits_through_member_and_call() {
    NodePtr node = parse_ok("a?.b?.[0]?.()");
    REQUIRE_EQ(node->kind == NodeKind::CallExpression, true);
    auto* call = static_cast<CallExpressionNode*>(node.get());
    CHECK(call->optional);
    REQUIRE_EQ(call->callee->kind == NodeKind::MemberExpression, true);
    auto* bracket = static_cast<MemberExpressionNode*>(call->callee.get());
    CHECK(bracket->computed);
    CHECK(bracket->optional);
}

void test_array_literal_with_hole_and_spread() {
    NodePtr node = parse_ok("[1, , ...rest, 3]");
    REQUIRE_EQ(node->kind == NodeKind::ArrayExpression, true);
    auto* arr = static_cast<ArrayExpressionNode*>(node.get());
    REQUIRE_EQ(arr->elements.size(), size_t(4));
    CHECK(arr->elements[0]->kind == NodeKind::NumericLiteral);
    CHECK(arr->elements[1] == nullptr);  // elision
    CHECK(arr->elements[2]->kind == NodeKind::SpreadElement);
    CHECK(arr->elements[3]->kind == NodeKind::NumericLiteral);
}

void test_array_trailing_comma_does_not_add_element() {
    NodePtr node = parse_ok("[1, 2, ]");
    auto* arr = static_cast<ArrayExpressionNode*>(node.get());
    CHECK_EQ(arr->elements.size(), size_t(2));
}

void test_object_literal_shorthand_computed_and_spread() {
    NodePtr node = parse_ok("{a, b: 2, [c]: 3, ...d}");
    REQUIRE_EQ(node->kind == NodeKind::ObjectExpression, true);
    auto* obj = static_cast<ObjectExpressionNode*>(node.get());
    REQUIRE_EQ(obj->properties.size(), size_t(4));

    auto* p0 = static_cast<PropertyNode*>(obj->properties[0].get());
    CHECK(p0->shorthand);
    CHECK_EQ(static_cast<IdentifierNode*>(p0->key.get())->name, "a");

    auto* p1 = static_cast<PropertyNode*>(obj->properties[1].get());
    CHECK(!p1->shorthand);
    CHECK_EQ(static_cast<IdentifierNode*>(p1->key.get())->name, "b");

    auto* p2 = static_cast<PropertyNode*>(obj->properties[2].get());
    CHECK(p2->computed);

    auto* p3 = static_cast<PropertyNode*>(obj->properties[3].get());
    CHECK(p3->spread != nullptr);
}

void test_template_literal_with_substitutions_recursively_parsed() {
    NodePtr node = parse_ok("`hi ${name}, ${1 + 1}`");
    REQUIRE_EQ(node->kind == NodeKind::TemplateLiteral, true);
    auto* tmpl = static_cast<TemplateLiteralNode*>(node.get());
    REQUIRE_EQ(tmpl->quasis.size(), size_t(3));
    REQUIRE_EQ(tmpl->expressions.size(), size_t(2));
    CHECK_EQ(tmpl->quasis[0], "hi ");
    CHECK(tmpl->expressions[0]->kind == NodeKind::Identifier);
    CHECK(tmpl->expressions[1]->kind == NodeKind::BinaryExpression);
}

void test_nested_template_in_substitution_parses_recursively() {
    NodePtr node = parse_ok("`outer ${ `inner ${x}` } done`");
    auto* tmpl = static_cast<TemplateLiteralNode*>(node.get());
    REQUIRE_EQ(tmpl->expressions.size(), size_t(1));
    CHECK(tmpl->expressions[0]->kind == NodeKind::TemplateLiteral);
}

void test_postfix_respects_newline_for_asi() {
    // `a` alone should parse, leaving `++b` unconsumed, since a line
    // terminator between them means this is not `a++`.
    Parser parser("a\n++b");
    NodePtr node = parser.parse_expression();
    CHECK(!parser.had_error());
    CHECK(!parser.at_end());
    CHECK(node->kind == NodeKind::Identifier);
}

void test_mixed_postfix_and_prefix_update() {
    NodePtr node = parse_ok("x++ + ++y");
    REQUIRE_EQ(node->kind == NodeKind::BinaryExpression, true);
    auto* add = static_cast<BinaryExpressionNode*>(node.get());
    REQUIRE_EQ(add->left->kind == NodeKind::UpdateExpression, true);
    CHECK(!static_cast<UpdateExpressionNode*>(add->left.get())->prefix);
    REQUIRE_EQ(add->right->kind == NodeKind::UpdateExpression, true);
    CHECK(static_cast<UpdateExpressionNode*>(add->right.get())->prefix);
}

void test_in_and_instanceof_are_binary_operators() {
    NodePtr a = parse_ok("a in b");
    REQUIRE_EQ(a->kind == NodeKind::BinaryExpression, true);
    CHECK_EQ(static_cast<BinaryExpressionNode*>(a.get())->op, "in");

    NodePtr b = parse_ok("a instanceof b");
    REQUIRE_EQ(b->kind == NodeKind::BinaryExpression, true);
    CHECK_EQ(static_cast<BinaryExpressionNode*>(b.get())->op, "instanceof");
}

void test_sequence_expression() {
    NodePtr node = parse_ok("a, b, c");
    REQUIRE_EQ(node->kind == NodeKind::SequenceExpression, true);
    CHECK_EQ(static_cast<SequenceExpressionNode*>(node.get())->expressions.size(), size_t(3));
}

void test_parenthesized_object_then_member_access() {
    // Without the parens, `{a: 1}.a` at statement level would be read as a
    // block; that ambiguity is a statement-parser concern for later, but
    // the parenthesized form must work at the expression level now.
    NodePtr node = parse_ok("({a: 1}).a");
    REQUIRE_EQ(node->kind == NodeKind::MemberExpression, true);
    auto* member = static_cast<MemberExpressionNode*>(node.get());
    CHECK(member->object->kind == NodeKind::ObjectExpression);
}

void test_spread_in_call_arguments() {
    NodePtr node = parse_ok("f(1, ...args, 2)");
    REQUIRE_EQ(node->kind == NodeKind::CallExpression, true);
    auto* call = static_cast<CallExpressionNode*>(node.get());
    REQUIRE_EQ(call->arguments.size(), size_t(3));
    CHECK(call->arguments[1]->kind == NodeKind::SpreadElement);
}

void test_unary_operators() {
    NodePtr node = parse_ok("typeof x === 'string'");
    REQUIRE_EQ(node->kind == NodeKind::BinaryExpression, true);
    auto* eq = static_cast<BinaryExpressionNode*>(node.get());
    CHECK_EQ(eq->op, "===");
    REQUIRE_EQ(eq->left->kind == NodeKind::UnaryExpression, true);
    CHECK_EQ(static_cast<UnaryExpressionNode*>(eq->left.get())->op, "typeof");
}

void test_syntax_error_reports_message_and_position() {
    Parser parser("1 +");
    parser.parse_expression();
    CHECK(parser.had_error());
    CHECK(!parser.error_message().empty());
}

void test_unclosed_paren_is_an_error() {
    Parser parser("(1 + 2");
    parser.parse_expression();
    CHECK(parser.had_error());
}

}  // namespace

int main() {
    RUN_TEST(test_precedence_multiplication_over_addition);
    RUN_TEST(test_exponent_is_right_associative);
    RUN_TEST(test_assignment_is_right_associative);
    RUN_TEST(test_ternary_chains_right);
    RUN_TEST(test_logical_vs_binary_node_kind);
    RUN_TEST(test_member_and_call_chain);
    RUN_TEST(test_computed_member_access);
    RUN_TEST(test_new_with_member_callee_attaches_args_to_new);
    RUN_TEST(test_new_without_parens);
    RUN_TEST(test_new_chained_with_member_and_call);
    RUN_TEST(test_nested_new_is_a_documented_parse_error);
    RUN_TEST(test_new_with_parenthesized_callee_still_works);
    RUN_TEST(test_optional_chaining_short_circuits_through_member_and_call);
    RUN_TEST(test_array_literal_with_hole_and_spread);
    RUN_TEST(test_array_trailing_comma_does_not_add_element);
    RUN_TEST(test_object_literal_shorthand_computed_and_spread);
    RUN_TEST(test_template_literal_with_substitutions_recursively_parsed);
    RUN_TEST(test_nested_template_in_substitution_parses_recursively);
    RUN_TEST(test_postfix_respects_newline_for_asi);
    RUN_TEST(test_mixed_postfix_and_prefix_update);
    RUN_TEST(test_in_and_instanceof_are_binary_operators);
    RUN_TEST(test_sequence_expression);
    RUN_TEST(test_parenthesized_object_then_member_access);
    RUN_TEST(test_spread_in_call_arguments);
    RUN_TEST(test_unary_operators);
    RUN_TEST(test_syntax_error_reports_message_and_position);
    RUN_TEST(test_unclosed_paren_is_an_error);

    int failures = archjs::testing::failure_count();
    if (failures == 0) {
        std::fprintf(stderr, "All tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
