#include "archjs/parser.h"

#include <string>

#include "micro_test.h"

using archjs::BinaryExpressionNode;
using archjs::BlockStatementNode;
using archjs::BreakStatementNode;
using archjs::CallExpressionNode;
using archjs::ContinueStatementNode;
using archjs::DoWhileStatementNode;
using archjs::ExpressionStatementNode;
using archjs::ForInStatementNode;
using archjs::ForOfStatementNode;
using archjs::ForStatementNode;
using archjs::FunctionDeclarationNode;
using archjs::IdentifierNode;
using archjs::IfStatementNode;
using archjs::LabeledStatementNode;
using archjs::NodeKind;
using archjs::NodePtr;
using archjs::Parser;
using archjs::ProgramNode;
using archjs::ReturnStatementNode;
using archjs::SwitchCaseNode;
using archjs::SwitchStatementNode;
using archjs::ThrowStatementNode;
using archjs::TryStatementNode;
using archjs::VariableDeclarationNode;
using archjs::WhileStatementNode;

namespace {

NodePtr parse_program_ok(const std::string& src) {
    Parser parser(src);
    NodePtr node = parser.parse_program();
    CHECK(!parser.had_error());
    return node;
}

const ProgramNode* as_program(const NodePtr& node) {
    return static_cast<const ProgramNode*>(node.get());
}

void test_program_with_multiple_statements() {
    NodePtr node = parse_program_ok("let x = 1;\nx;");
    auto* program = as_program(node);
    REQUIRE_EQ(program->body.size(), size_t(2));
    CHECK(program->body[0]->kind == NodeKind::VariableDeclaration);
    CHECK(program->body[1]->kind == NodeKind::ExpressionStatement);
}

void test_semicolon_terminates_expression_statement() {
    NodePtr node = parse_program_ok("a; b;");
    CHECK_EQ(as_program(node)->body.size(), size_t(2));
}

void test_asi_via_newline() {
    NodePtr node = parse_program_ok("a\nb");
    CHECK_EQ(as_program(node)->body.size(), size_t(2));
}

void test_asi_via_closing_brace() {
    NodePtr node = parse_program_ok("{ a }");
    auto* program = as_program(node);
    REQUIRE_EQ(program->body.size(), size_t(1));
    REQUIRE_EQ(program->body[0]->kind == NodeKind::BlockStatement, true);
    auto* block = static_cast<BlockStatementNode*>(program->body[0].get());
    CHECK_EQ(block->body.size(), size_t(1));
}

void test_no_semicolon_no_newline_is_an_error() {
    Parser parser("a b");
    parser.parse_program();
    CHECK(parser.had_error());
}

void test_asi_gotcha_does_not_insert_semicolon_when_grammar_can_continue() {
    // The classic ASI gotcha: '(' on the next line still continues the
    // statement as a call, since the grammar permits it. Real JS parses
    // this as ONE statement, not two; that's a deliberate consequence of
    // how ASI works, not a bug, and worth pinning down with a test.
    NodePtr node = parse_program_ok("let x = f\n(g)()");
    auto* program = as_program(node);
    REQUIRE_EQ(program->body.size(), size_t(1));
    REQUIRE_EQ(program->body[0]->kind == NodeKind::VariableDeclaration, true);
}

void test_variable_declaration_multiple_declarators() {
    NodePtr node = parse_program_ok("var a = 1, b = 2, c;");
    auto* decl = static_cast<VariableDeclarationNode*>(as_program(node)->body[0].get());
    CHECK_EQ(decl->kind, "var");
    REQUIRE_EQ(decl->declarations.size(), size_t(3));
    CHECK(decl->declarations[2]->kind == NodeKind::VariableDeclarator);
}

void test_let_is_contextual_but_still_parses_as_declaration() {
    // 'let' arrives from the lexer as an Identifier token, not a Keyword;
    // the parser must still recognize it as a declaration keyword.
    NodePtr node = parse_program_ok("let x = 1;");
    CHECK(as_program(node)->body[0]->kind == NodeKind::VariableDeclaration);
}

void test_if_else_if_chain() {
    NodePtr node = parse_program_ok("if (a) { b(); } else if (c) { d(); } else { e(); }");
    auto* outer = static_cast<IfStatementNode*>(as_program(node)->body[0].get());
    REQUIRE_EQ(outer->alternate->kind == NodeKind::IfStatement, true);
    auto* inner = static_cast<IfStatementNode*>(outer->alternate.get());
    CHECK(inner->alternate->kind == NodeKind::BlockStatement);
}

void test_dangling_else_binds_to_nearest_if() {
    NodePtr node = parse_program_ok("if (a) if (b) c(); else d();");
    auto* outer = static_cast<IfStatementNode*>(as_program(node)->body[0].get());
    CHECK(outer->alternate == nullptr);
    REQUIRE_EQ(outer->consequent->kind == NodeKind::IfStatement, true);
    auto* inner = static_cast<IfStatementNode*>(outer->consequent.get());
    CHECK(inner->alternate != nullptr);
}

void test_while_and_do_while() {
    NodePtr w = parse_program_ok("while (x < 10) x++;");
    CHECK(as_program(w)->body[0]->kind == NodeKind::WhileStatement);

    NodePtr d = parse_program_ok("do { x++; } while (x < 10);");
    auto* dw = static_cast<DoWhileStatementNode*>(as_program(d)->body[0].get());
    CHECK(dw->body->kind == NodeKind::BlockStatement);
    CHECK(dw->test->kind == NodeKind::BinaryExpression);
}

void test_classic_for_all_clauses_present() {
    NodePtr node = parse_program_ok("for (let i = 0; i < 10; i++) { sum += i; }");
    auto* f = static_cast<ForStatementNode*>(as_program(node)->body[0].get());
    CHECK(f->init->kind == NodeKind::VariableDeclaration);
    CHECK(f->test->kind == NodeKind::BinaryExpression);
    CHECK(f->update->kind == NodeKind::UpdateExpression);
}

void test_classic_for_all_clauses_absent() {
    NodePtr node = parse_program_ok("for (;;) { break; }");
    auto* f = static_cast<ForStatementNode*>(as_program(node)->body[0].get());
    CHECK(f->init == nullptr);
    CHECK(f->test == nullptr);
    CHECK(f->update == nullptr);
}

void test_for_in_with_plain_identifier() {
    NodePtr node = parse_program_ok("for (x in obj) { use(x); }");
    auto* f = static_cast<ForInStatementNode*>(as_program(node)->body[0].get());
    CHECK(f->left->kind == NodeKind::Identifier);
}

void test_for_in_with_declaration() {
    NodePtr node = parse_program_ok("for (let x in obj) { use(x); }");
    auto* f = static_cast<ForInStatementNode*>(as_program(node)->body[0].get());
    CHECK(f->left->kind == NodeKind::VariableDeclaration);
}

void test_for_of_with_const() {
    NodePtr node = parse_program_ok("for (const v of items) { use(v); }");
    auto* f = static_cast<ForOfStatementNode*>(as_program(node)->body[0].get());
    CHECK(f->left->kind == NodeKind::VariableDeclaration);
}

void test_for_in_mixed_with_semicolons_is_an_error() {
    // Not valid JS: a for-in header has no semicolon clauses.
    Parser parser("for (a in b; ; ) {}");
    parser.parse_program();
    CHECK(parser.had_error());
}

void test_parenthesized_in_inside_classic_for_init_works() {
    // Parens make the 'in' unambiguous, so this is a classic for-loop with
    // a binary 'in' expression as its init, not a for-in loop.
    NodePtr node = parse_program_ok("for ((a in b); ; ) {}");
    auto* f = static_cast<ForStatementNode*>(as_program(node)->body[0].get());
    REQUIRE_EQ(f->init->kind == NodeKind::BinaryExpression, true);
    CHECK_EQ(static_cast<BinaryExpressionNode*>(f->init.get())->op, "in");
}

void test_in_allowed_in_for_condition_clause() {
    // The noIn restriction only applies to the init clause, not the
    // condition or update clauses.
    NodePtr node = parse_program_ok("for (a = 1; a in obj; a++) {}");
    auto* f = static_cast<ForStatementNode*>(as_program(node)->body[0].get());
    REQUIRE_EQ(f->test->kind == NodeKind::BinaryExpression, true);
    CHECK_EQ(static_cast<BinaryExpressionNode*>(f->test.get())->op, "in");
}

void test_function_declaration() {
    NodePtr node = parse_program_ok("function add(a, b) { return a + b; }");
    auto* fn = static_cast<FunctionDeclarationNode*>(as_program(node)->body[0].get());
    CHECK_EQ(fn->name, "add");
    REQUIRE_EQ(fn->params.size(), size_t(2));
    REQUIRE_EQ(fn->body->kind == NodeKind::BlockStatement, true);
    auto* body = static_cast<BlockStatementNode*>(fn->body.get());
    REQUIRE_EQ(body->body.size(), size_t(1));
    CHECK(body->body[0]->kind == NodeKind::ReturnStatement);
}

void test_return_with_and_without_argument() {
    NodePtr with_arg = parse_program_ok("function f() { return 5; }");
    auto* fn1 = static_cast<FunctionDeclarationNode*>(as_program(with_arg)->body[0].get());
    auto* body1 = static_cast<BlockStatementNode*>(fn1->body.get());
    auto* ret1 = static_cast<ReturnStatementNode*>(body1->body[0].get());
    CHECK(ret1->argument != nullptr);

    NodePtr no_arg = parse_program_ok("function f() { return; }");
    auto* fn2 = static_cast<FunctionDeclarationNode*>(as_program(no_arg)->body[0].get());
    auto* body2 = static_cast<BlockStatementNode*>(fn2->body.get());
    auto* ret2 = static_cast<ReturnStatementNode*>(body2->body[0].get());
    CHECK(ret2->argument == nullptr);
}

void test_return_asi_no_argument_across_newline() {
    // A line terminator right after 'return' means no argument: this must
    // NOT parse as `return (5 + 3)`.
    NodePtr node = parse_program_ok("function f() { return\n5; }");
    auto* fn = static_cast<FunctionDeclarationNode*>(as_program(node)->body[0].get());
    auto* body = static_cast<BlockStatementNode*>(fn->body.get());
    REQUIRE_EQ(body->body.size(), size_t(2));
    auto* ret = static_cast<ReturnStatementNode*>(body->body[0].get());
    CHECK(ret->argument == nullptr);
    CHECK(body->body[1]->kind == NodeKind::ExpressionStatement);
}

void test_return_no_asi_when_newline_is_later_in_expression() {
    // The newline here is inside the expression, after '5', not right
    // after 'return': this must parse as `return (5 + 3)`, one statement.
    NodePtr node = parse_program_ok("function f() { return 5\n+3; }");
    auto* fn = static_cast<FunctionDeclarationNode*>(as_program(node)->body[0].get());
    auto* body = static_cast<BlockStatementNode*>(fn->body.get());
    REQUIRE_EQ(body->body.size(), size_t(1));
    auto* ret = static_cast<ReturnStatementNode*>(body->body[0].get());
    REQUIRE_EQ(ret->argument->kind == NodeKind::BinaryExpression, true);
}

void test_break_and_continue_with_labels() {
    NodePtr node = parse_program_ok("outer: for (;;) { for (;;) { continue outer; break outer; } }");
    auto* labeled = static_cast<LabeledStatementNode*>(as_program(node)->body[0].get());
    CHECK_EQ(labeled->label, "outer");
}

void test_throw_requires_argument_and_rejects_newline() {
    NodePtr ok = parse_program_ok("function f() { throw new Error('x'); }");
    auto* fn = static_cast<FunctionDeclarationNode*>(as_program(ok)->body[0].get());
    auto* body = static_cast<BlockStatementNode*>(fn->body.get());
    CHECK(body->body[0]->kind == NodeKind::ThrowStatement);

    // 'throw' followed by a newline is always a syntax error: an argument
    // is mandatory and ASI is not allowed to supply an empty one.
    Parser parser("throw\n5;");
    parser.parse_program();
    CHECK(parser.had_error());
}

void test_try_catch_finally() {
    NodePtr node = parse_program_ok("try { risky(); } catch (e) { handle(e); } finally { cleanup(); }");
    auto* t = static_cast<TryStatementNode*>(as_program(node)->body[0].get());
    CHECK(t->handler != nullptr);
    CHECK(t->finalizer != nullptr);
}

void test_try_catch_without_binding() {
    // The "optional catch binding" form, `catch { ... }` with no `(param)`.
    NodePtr node = parse_program_ok("try { risky(); } catch { handle(); }");
    auto* t = static_cast<TryStatementNode*>(as_program(node)->body[0].get());
    REQUIRE_EQ(t->handler != nullptr, true);
    auto* handler = static_cast<archjs::CatchClauseNode*>(t->handler.get());
    CHECK(handler->param == nullptr);
}

void test_try_without_catch_or_finally_is_an_error() {
    Parser parser("try { risky(); }");
    parser.parse_program();
    CHECK(parser.had_error());
}

void test_switch_with_case_default_and_multiple_statements() {
    NodePtr node = parse_program_ok(
        "switch (x) { case 1: a(); b(); break; case 2: c(); break; default: d(); }");
    auto* sw = static_cast<SwitchStatementNode*>(as_program(node)->body[0].get());
    REQUIRE_EQ(sw->cases.size(), size_t(3));

    auto* case1 = static_cast<SwitchCaseNode*>(sw->cases[0].get());
    CHECK(case1->test != nullptr);
    CHECK_EQ(case1->consequent.size(), size_t(3));  // a(); b(); break;

    auto* default_case = static_cast<SwitchCaseNode*>(sw->cases[2].get());
    CHECK(default_case->test == nullptr);
}

void test_switch_duplicate_default_is_an_error() {
    Parser parser("switch (x) { default: a(); default: b(); }");
    parser.parse_program();
    CHECK(parser.had_error());
}

void test_block_scoping_of_a_bare_expression() {
    NodePtr node = parse_program_ok("{ a; b; }");
    auto* block = static_cast<BlockStatementNode*>(as_program(node)->body[0].get());
    CHECK_EQ(block->body.size(), size_t(2));
}

void test_empty_statement() {
    NodePtr node = parse_program_ok(";;;");
    CHECK_EQ(as_program(node)->body.size(), size_t(3));
}

void test_malformed_input_terminates_without_hanging() {
    // A block that never closes, followed by garbage: this must still
    // return (rather than loop forever) thanks to the token_count_
    // safety net, and must report an error.
    Parser parser("{ { { ");
    parser.parse_program();
    CHECK(parser.had_error());
}

}  // namespace

int main() {
    RUN_TEST(test_program_with_multiple_statements);
    RUN_TEST(test_semicolon_terminates_expression_statement);
    RUN_TEST(test_asi_via_newline);
    RUN_TEST(test_asi_via_closing_brace);
    RUN_TEST(test_no_semicolon_no_newline_is_an_error);
    RUN_TEST(test_asi_gotcha_does_not_insert_semicolon_when_grammar_can_continue);
    RUN_TEST(test_variable_declaration_multiple_declarators);
    RUN_TEST(test_let_is_contextual_but_still_parses_as_declaration);
    RUN_TEST(test_if_else_if_chain);
    RUN_TEST(test_dangling_else_binds_to_nearest_if);
    RUN_TEST(test_while_and_do_while);
    RUN_TEST(test_classic_for_all_clauses_present);
    RUN_TEST(test_classic_for_all_clauses_absent);
    RUN_TEST(test_for_in_with_plain_identifier);
    RUN_TEST(test_for_in_with_declaration);
    RUN_TEST(test_for_of_with_const);
    RUN_TEST(test_for_in_mixed_with_semicolons_is_an_error);
    RUN_TEST(test_parenthesized_in_inside_classic_for_init_works);
    RUN_TEST(test_in_allowed_in_for_condition_clause);
    RUN_TEST(test_function_declaration);
    RUN_TEST(test_return_with_and_without_argument);
    RUN_TEST(test_return_asi_no_argument_across_newline);
    RUN_TEST(test_return_no_asi_when_newline_is_later_in_expression);
    RUN_TEST(test_break_and_continue_with_labels);
    RUN_TEST(test_throw_requires_argument_and_rejects_newline);
    RUN_TEST(test_try_catch_finally);
    RUN_TEST(test_try_catch_without_binding);
    RUN_TEST(test_try_without_catch_or_finally_is_an_error);
    RUN_TEST(test_switch_with_case_default_and_multiple_statements);
    RUN_TEST(test_switch_duplicate_default_is_an_error);
    RUN_TEST(test_block_scoping_of_a_bare_expression);
    RUN_TEST(test_empty_statement);
    RUN_TEST(test_malformed_input_terminates_without_hanging);

    int failures = archjs::testing::failure_count();
    if (failures == 0) {
        std::fprintf(stderr, "All tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
