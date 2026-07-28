#include "archjs/parser.h"

#include <unordered_map>
#include <unordered_set>

namespace archjs {

namespace {

int binary_precedence(const std::string& op) {
    static const std::unordered_map<std::string, int> table = {
        {"??", 1}, {"||", 2}, {"&&", 3},
        {"|", 4}, {"^", 5}, {"&", 6},
        {"==", 7}, {"!=", 7}, {"===", 7}, {"!==", 7},
        {"<", 8}, {">", 8}, {"<=", 8}, {">=", 8}, {"instanceof", 8}, {"in", 8},
        {"<<", 9}, {">>", 9}, {">>>", 9},
        {"+", 10}, {"-", 10},
        {"*", 11}, {"/", 11}, {"%", 11},
        {"**", 12},
    };
    auto it = table.find(op);
    return it == table.end() ? -1 : it->second;
}

bool is_right_associative(const std::string& op) { return op == "**"; }

// Returns the operator text if `tok` is usable as a binary operator here,
// or an empty string otherwise. `in`/`instanceof` are Keyword-typed, so
// they need their own check alongside the Punctuator one. `allow_in` is
// false while parsing a classic for-loop's init clause; see Parser::no_in_.
std::string current_binary_op(const Token& tok, bool allow_in) {
    if (tok.type == TokenType::Punctuator && binary_precedence(tok.lexeme) >= 0) return tok.lexeme;
    if (tok.type == TokenType::Keyword && tok.lexeme == "instanceof") return tok.lexeme;
    if (tok.type == TokenType::Keyword && tok.lexeme == "in" && allow_in) return tok.lexeme;
    return "";
}

bool is_assignment_operator(const std::string& op) {
    static const std::unordered_set<std::string> ops = {
        "=", "+=", "-=", "*=", "/=", "%=", "**=", "<<=", ">>=", ">>>=",
        "&=", "|=", "^=", "&&=", "||=", "?\?=",
    };
    return ops.count(op) > 0;
}

// Temporarily overrides a bool for the guard's lifetime, restoring the
// prior value on scope exit. Used for Parser::no_in_.
class ScopedFlag {
public:
    ScopedFlag(bool& flag, bool value) : flag_(flag), saved_(flag) { flag_ = value; }
    ~ScopedFlag() { flag_ = saved_; }
    ScopedFlag(const ScopedFlag&) = delete;
    ScopedFlag& operator=(const ScopedFlag&) = delete;

private:
    bool& flag_;
    bool saved_;
};

}  // namespace

Parser::Parser(std::string source) : lexer_(std::move(source)) { advance(); }

void Parser::advance() {
    current_ = lexer_.next();
    token_count_++;
}

bool Parser::at_end() const { return current_.type == TokenType::EndOfFile; }

bool Parser::check_punct(const char* text) const {
    return current_.type == TokenType::Punctuator && current_.lexeme == text;
}

bool Parser::match_punct(const char* text) {
    if (!check_punct(text)) return false;
    advance();
    return true;
}

void Parser::expect_punct(const char* text, const char* context) {
    if (!match_punct(text)) {
        fail(std::string("expected '") + text + "' (" + context + "), got '" + current_.lexeme + "'");
    }
}

bool Parser::is_declaration_keyword() const {
    // 'var' and 'const' are reserved words (Keyword-typed); 'let' is
    // contextual (Identifier-typed) for backward compatibility, per spec.
    if (current_.type != TokenType::Keyword && current_.type != TokenType::Identifier) return false;
    return current_.lexeme == "var" || current_.lexeme == "let" || current_.lexeme == "const";
}

void Parser::consume_semicolon(const char* context) {
    if (match_punct(";")) return;
    // Automatic semicolon insertion: allowed before '}', at end of input,
    // or when a line terminator separates this statement from the next
    // token. Otherwise it's a real error.
    if (check_punct("}") || at_end() || current_.newline_before) return;
    fail(std::string("expected ';' (") + context + "), got '" + current_.lexeme + "'");
}

void Parser::fail(const std::string& message) {
    // Only the first error is kept: once something has gone wrong, later
    // messages are usually just noise cascading from the same root cause.
    if (had_error_) return;
    had_error_ = true;
    error_message_ = message + " at line " + std::to_string(current_.line) +
                      ", column " + std::to_string(current_.column);
}

NodePtr Parser::parse_expression() {
    NodePtr first = parse_assignment();
    if (!check_punct(",")) return first;

    auto seq = std::make_unique<SequenceExpressionNode>();
    seq->line = first->line;
    seq->column = first->column;
    seq->expressions.push_back(std::move(first));
    while (match_punct(",")) {
        seq->expressions.push_back(parse_assignment());
    }
    return seq;
}

NodePtr Parser::parse_assignment() {
    NodePtr left = parse_conditional();
    if (current_.type == TokenType::Punctuator && is_assignment_operator(current_.lexeme)) {
        std::string op = current_.lexeme;
        advance();
        NodePtr right = parse_assignment();  // right-associative
        auto node = std::make_unique<AssignmentExpressionNode>();
        node->line = left->line;
        node->column = left->column;
        node->op = op;
        node->left = std::move(left);
        node->right = std::move(right);
        return node;
    }
    return left;
}

NodePtr Parser::parse_conditional() {
    NodePtr test = parse_binary(1);
    if (!check_punct("?")) return test;
    advance();
    NodePtr consequent = parse_assignment();
    expect_punct(":", "':' in conditional expression");
    NodePtr alternate = parse_assignment();  // right-recursion chains `a?b:c?d:e`

    auto node = std::make_unique<ConditionalExpressionNode>();
    node->line = test->line;
    node->column = test->column;
    node->test = std::move(test);
    node->consequent = std::move(consequent);
    node->alternate = std::move(alternate);
    return node;
}

NodePtr Parser::parse_binary(int min_precedence) {
    NodePtr left = parse_unary();
    for (;;) {
        std::string op = current_binary_op(current_, !no_in_);
        if (op.empty()) break;
        int prec = binary_precedence(op);
        if (prec < min_precedence) break;

        advance();
        int next_min = is_right_associative(op) ? prec : prec + 1;
        int left_line = left->line, left_col = left->column;
        NodePtr right = parse_binary(next_min);

        NodePtr node;
        if (op == "&&" || op == "||" || op == "??") {
            auto n = std::make_unique<LogicalExpressionNode>();
            n->op = op;
            n->left = std::move(left);
            n->right = std::move(right);
            node = std::move(n);
        } else {
            auto n = std::make_unique<BinaryExpressionNode>();
            n->op = op;
            n->left = std::move(left);
            n->right = std::move(right);
            node = std::move(n);
        }
        node->line = left_line;
        node->column = left_col;
        left = std::move(node);
    }
    return left;
}

NodePtr Parser::parse_unary() {
    static const std::unordered_set<std::string> prefix_punct_ops = {"!", "~", "+", "-"};
    static const std::unordered_set<std::string> prefix_keyword_ops = {"typeof", "void", "delete"};

    if (current_.type == TokenType::Punctuator &&
        (current_.lexeme == "++" || current_.lexeme == "--")) {
        std::string op = current_.lexeme;
        int line = current_.line, col = current_.column;
        advance();
        auto node = std::make_unique<UpdateExpressionNode>();
        node->line = line;
        node->column = col;
        node->op = op;
        node->prefix = true;
        node->argument = parse_unary();
        return node;
    }

    if ((current_.type == TokenType::Punctuator && prefix_punct_ops.count(current_.lexeme)) ||
        (current_.type == TokenType::Keyword && prefix_keyword_ops.count(current_.lexeme))) {
        std::string op = current_.lexeme;
        int line = current_.line, col = current_.column;
        advance();
        auto node = std::make_unique<UnaryExpressionNode>();
        node->line = line;
        node->column = col;
        node->op = op;
        node->argument = parse_unary();
        return node;
    }

    return parse_postfix();
}

NodePtr Parser::parse_postfix() {
    NodePtr expr = parse_lhs_expression();
    if (current_.type == TokenType::Punctuator &&
        (current_.lexeme == "++" || current_.lexeme == "--") && !current_.newline_before) {
        std::string op = current_.lexeme;
        auto node = std::make_unique<UpdateExpressionNode>();
        node->line = expr->line;
        node->column = expr->column;
        node->op = op;
        node->prefix = false;
        node->argument = std::move(expr);
        advance();
        return node;
    }
    return expr;
}

NodePtr Parser::parse_lhs_expression() {
    NodePtr base = (current_.type == TokenType::Keyword && current_.lexeme == "new")
                       ? parse_new_expression()
                       : parse_primary();
    return parse_call_or_member(std::move(base));
}

NodePtr Parser::parse_new_expression() {
    int line = current_.line, col = current_.column;
    advance();  // consume 'new'

    // Deliberately restricted to a member-access chain (no calls, no
    // further bare 'new'): see the class comment for why `new new Foo()`
    // is out of scope, and why `new (expr)()` still works (the parens are
    // handled as a grouped primary expression, not by this function).
    NodePtr callee = parse_member_only_chain(parse_primary());

    auto node = std::make_unique<NewExpressionNode>();
    node->line = line;
    node->column = col;
    node->callee = std::move(callee);
    if (check_punct("(")) {
        node->arguments = parse_arguments();
    }
    return node;
}

NodePtr Parser::parse_member_only_chain(NodePtr base) {
    for (;;) {
        if (check_punct(".")) {
            advance();
            auto node = std::make_unique<MemberExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->computed = false;
            node->property = parse_identifier_name();
            node->object = std::move(base);
            base = std::move(node);
        } else if (match_punct("[")) {
            auto node = std::make_unique<MemberExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->computed = true;
            node->property = parse_computed_property();
            node->object = std::move(base);
            base = std::move(node);
        } else {
            break;
        }
    }
    return base;
}

NodePtr Parser::parse_call_or_member(NodePtr base) {
    for (;;) {
        if (check_punct(".")) {
            advance();
            auto node = std::make_unique<MemberExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->computed = false;
            node->property = parse_identifier_name();
            node->object = std::move(base);
            base = std::move(node);
        } else if (match_punct("[")) {
            auto node = std::make_unique<MemberExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->computed = true;
            node->property = parse_computed_property();
            node->object = std::move(base);
            base = std::move(node);
        } else if (check_punct("(")) {
            auto node = std::make_unique<CallExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->callee = std::move(base);
            node->arguments = parse_arguments();
            base = std::move(node);
        } else if (check_punct("?.")) {
            advance();
            if (check_punct("(")) {
                auto node = std::make_unique<CallExpressionNode>();
                node->line = base->line;
                node->column = base->column;
                node->optional = true;
                node->callee = std::move(base);
                node->arguments = parse_arguments();
                base = std::move(node);
            } else if (match_punct("[")) {
                auto node = std::make_unique<MemberExpressionNode>();
                node->line = base->line;
                node->column = base->column;
                node->computed = true;
                node->optional = true;
                node->property = parse_computed_property();
                node->object = std::move(base);
                base = std::move(node);
            } else {
                auto node = std::make_unique<MemberExpressionNode>();
                node->line = base->line;
                node->column = base->column;
                node->computed = false;
                node->optional = true;
                node->property = parse_identifier_name();
                node->object = std::move(base);
                base = std::move(node);
            }
        } else {
            break;
        }
    }
    return base;
}

NodePtr Parser::parse_identifier_name() {
    // Property names after '.' or '?.' can be any IdentifierName, reserved
    // words included (obj.class, obj.new are both legal JS).
    if (current_.type != TokenType::Identifier && current_.type != TokenType::Keyword) {
        fail("expected a property name");
        auto node = std::make_unique<IdentifierNode>();
        node->line = current_.line;
        node->column = current_.column;
        return node;
    }
    auto node = std::make_unique<IdentifierNode>();
    node->name = current_.lexeme;
    node->line = current_.line;
    node->column = current_.column;
    advance();
    return node;
}

NodePtr Parser::parse_computed_property() {
    // Assumes the opening '[' was already consumed by the caller (every
    // call site uses match_punct("[") to get here). Brackets are
    // unambiguous on their own, so a bare 'in' is fine inside, even while
    // parsing a for-loop's init clause (see no_in_).
    ScopedFlag guard(no_in_, false);
    NodePtr expr = parse_expression();
    expect_punct("]", "closing ']' for computed member access");
    return expr;
}

std::vector<NodePtr> Parser::parse_arguments() {
    std::vector<NodePtr> args;
    expect_punct("(", "'(' to start an argument list");
    ScopedFlag guard(no_in_, false);  // '(' is unambiguous on its own
    if (!check_punct(")")) {
        for (;;) {
            if (check_punct("...")) {
                advance();
                auto spread = std::make_unique<SpreadElementNode>();
                spread->line = current_.line;
                spread->column = current_.column;
                spread->argument = parse_assignment();
                args.push_back(std::move(spread));
            } else {
                args.push_back(parse_assignment());
            }
            if (!match_punct(",")) break;
            if (check_punct(")")) break;  // trailing comma
        }
    }
    expect_punct(")", "closing ')' for an argument list");
    return args;
}

NodePtr Parser::parse_array_literal() {
    int line = current_.line, col = current_.column;
    expect_punct("[", "'[' to start an array literal");

    auto node = std::make_unique<ArrayExpressionNode>();
    node->line = line;
    node->column = col;
    ScopedFlag guard(no_in_, false);  // '[' is unambiguous on its own

    while (!check_punct("]") && current_.type != TokenType::EndOfFile) {
        if (check_punct(",")) {
            advance();
            node->elements.push_back(nullptr);  // elision, e.g. [1, , 3]
            continue;
        }
        if (check_punct("...")) {
            advance();
            auto spread = std::make_unique<SpreadElementNode>();
            spread->line = current_.line;
            spread->column = current_.column;
            spread->argument = parse_assignment();
            node->elements.push_back(std::move(spread));
        } else {
            node->elements.push_back(parse_assignment());
        }
        if (!check_punct("]")) {
            if (!match_punct(",")) break;
        }
    }
    expect_punct("]", "closing ']' for an array literal");
    return node;
}

NodePtr Parser::parse_object_literal() {
    int line = current_.line, col = current_.column;
    expect_punct("{", "'{' to start an object literal");

    auto node = std::make_unique<ObjectExpressionNode>();
    node->line = line;
    node->column = col;
    ScopedFlag guard(no_in_, false);  // '{' is unambiguous on its own

    while (!check_punct("}") && current_.type != TokenType::EndOfFile) {
        auto prop = std::make_unique<PropertyNode>();
        prop->line = current_.line;
        prop->column = current_.column;

        if (check_punct("...")) {
            advance();
            auto spread = std::make_unique<SpreadElementNode>();
            spread->argument = parse_assignment();
            prop->spread = std::move(spread);
        } else {
            if (match_punct("[")) {
                prop->computed = true;
                prop->key = parse_assignment();
                expect_punct("]", "closing ']' for a computed property key");
            } else if (current_.type == TokenType::StringLiteral) {
                auto key = std::make_unique<StringLiteralNode>();
                key->value = current_.string_value;
                key->line = current_.line;
                key->column = current_.column;
                prop->key = std::move(key);
                advance();
            } else if (current_.type == TokenType::NumericLiteral) {
                auto key = std::make_unique<NumericLiteralNode>();
                key->value = current_.numeric_value;
                key->is_big_int = current_.is_big_int;
                key->line = current_.line;
                key->column = current_.column;
                prop->key = std::move(key);
                advance();
            } else if (current_.type == TokenType::Identifier || current_.type == TokenType::Keyword) {
                auto key = std::make_unique<IdentifierNode>();
                key->name = current_.lexeme;
                key->line = current_.line;
                key->column = current_.column;
                prop->key = std::move(key);
                advance();
            } else {
                fail("expected a property key in an object literal");
            }

            if (match_punct(":")) {
                prop->value = parse_assignment();
            } else if (prop->key && prop->key->kind == NodeKind::Identifier && !prop->computed) {
                // Shorthand: { a } means { a: a }.
                prop->shorthand = true;
                auto value = std::make_unique<IdentifierNode>();
                value->name = static_cast<IdentifierNode*>(prop->key.get())->name;
                value->line = prop->key->line;
                value->column = prop->key->column;
                prop->value = std::move(value);
            } else {
                fail("expected ':' after a property key");
            }
        }

        node->properties.push_back(std::move(prop));

        if (!check_punct("}")) {
            if (!match_punct(",")) break;
        }
    }
    expect_punct("}", "closing '}' for an object literal");
    return node;
}

NodePtr Parser::parse_template_literal(const Token& tok) {
    auto node = std::make_unique<TemplateLiteralNode>();
    node->line = tok.line;
    node->column = tok.column;

    for (const auto& part : tok.template_parts) {
        if (part.is_expression) {
            // Recursively parse this substitution's raw source text with a
            // fresh Parser/Lexer pair. This is what the lexer's comment
            // means by "a parser will lex that text separately": nested
            // templates fall out of this for free, since the nested
            // template's own substitutions get the same treatment one
            // level down.
            Parser sub_parser(part.text);
            NodePtr expr = sub_parser.parse_expression();
            if (sub_parser.had_error() || !sub_parser.at_end()) {
                had_error_ = true;
                if (error_message_.empty()) {
                    error_message_ = sub_parser.had_error()
                                          ? ("in template substitution: " + sub_parser.error_message())
                                          : "unexpected extra content in template substitution";
                }
            }
            node->expressions.push_back(std::move(expr));
        } else {
            node->quasis.push_back(part.text);
        }
    }
    return node;
}

NodePtr Parser::parse_primary() {
    Token tok = current_;

    switch (tok.type) {
        case TokenType::NumericLiteral: {
            advance();
            auto node = std::make_unique<NumericLiteralNode>();
            node->value = tok.numeric_value;
            node->is_big_int = tok.is_big_int;
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
        case TokenType::StringLiteral: {
            advance();
            auto node = std::make_unique<StringLiteralNode>();
            node->value = tok.string_value;
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
        case TokenType::TemplateLiteral: {
            advance();
            return parse_template_literal(tok);
        }
        case TokenType::RegexLiteral: {
            advance();
            auto node = std::make_unique<RegexLiteralNode>();
            node->pattern = tok.regex_pattern;
            node->flags = tok.regex_flags;
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
        case TokenType::Identifier: {
            advance();
            auto node = std::make_unique<IdentifierNode>();
            node->name = tok.lexeme;
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
        case TokenType::Keyword: {
            if (tok.lexeme == "true" || tok.lexeme == "false") {
                advance();
                auto node = std::make_unique<BooleanLiteralNode>();
                node->value = (tok.lexeme == "true");
                node->line = tok.line;
                node->column = tok.column;
                return node;
            }
            if (tok.lexeme == "null") {
                advance();
                auto node = std::make_unique<NullLiteralNode>();
                node->line = tok.line;
                node->column = tok.column;
                return node;
            }
            if (tok.lexeme == "this") {
                advance();
                auto node = std::make_unique<IdentifierNode>();
                node->name = "this";
                node->line = tok.line;
                node->column = tok.column;
                return node;
            }
            fail("unexpected keyword '" + tok.lexeme + "' in an expression");
            advance();
            auto node = std::make_unique<IdentifierNode>();
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
        case TokenType::Punctuator: {
            if (tok.lexeme == "(") {
                advance();
                ScopedFlag guard(no_in_, false);  // '(' is unambiguous on its own
                NodePtr expr = parse_expression();
                expect_punct(")", "closing ')'");
                return expr;
            }
            if (tok.lexeme == "[") return parse_array_literal();
            if (tok.lexeme == "{") return parse_object_literal();
            fail("unexpected token '" + tok.lexeme + "' in an expression");
            advance();
            auto node = std::make_unique<IdentifierNode>();
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
        default: {
            fail(tok.error_message.empty() ? "unexpected end of input in an expression" : tok.error_message);
            if (tok.type != TokenType::EndOfFile) advance();
            auto node = std::make_unique<IdentifierNode>();
            node->line = tok.line;
            node->column = tok.column;
            return node;
        }
    }
}

// --- Statements ---

NodePtr Parser::parse_program() {
    auto node = std::make_unique<ProgramNode>();
    node->line = 1;
    node->column = 1;
    while (!at_end()) {
        long before = token_count_;
        node->body.push_back(parse_statement());
        if (token_count_ == before && !at_end()) advance();  // guarantee progress
    }
    return node;
}

NodePtr Parser::parse_statement() {
    if (check_punct("{")) return parse_block_statement();
    if (check_punct(";")) {
        advance();
        return std::make_unique<EmptyStatementNode>();
    }
    if (is_declaration_keyword()) {
        NodePtr decl = parse_variable_declaration();
        consume_semicolon("after a variable declaration");
        return decl;
    }
    if (current_.type == TokenType::Keyword) {
        if (current_.lexeme == "if") return parse_if_statement();
        if (current_.lexeme == "while") return parse_while_statement();
        if (current_.lexeme == "do") return parse_do_while_statement();
        if (current_.lexeme == "for") return parse_for_statement();
        if (current_.lexeme == "function") return parse_function_declaration();
        if (current_.lexeme == "return") return parse_return_statement();
        if (current_.lexeme == "break") return parse_break_statement();
        if (current_.lexeme == "continue") return parse_continue_statement();
        if (current_.lexeme == "throw") return parse_throw_statement();
        if (current_.lexeme == "try") return parse_try_statement();
        if (current_.lexeme == "switch") return parse_switch_statement();
    }
    return parse_expression_statement();
}

NodePtr Parser::parse_block_statement() {
    int line = current_.line, col = current_.column;
    expect_punct("{", "'{' to start a block");
    auto node = std::make_unique<BlockStatementNode>();
    node->line = line;
    node->column = col;
    while (!check_punct("}") && !at_end()) {
        long before = token_count_;
        node->body.push_back(parse_statement());
        if (token_count_ == before && !at_end()) advance();
    }
    expect_punct("}", "closing '}' for a block");
    return node;
}

NodePtr Parser::parse_expression_statement() {
    int line = current_.line, col = current_.column;
    // A bare identifier immediately followed by ':' is a LabeledStatement,
    // not an expression statement; the leading-identifier check avoids
    // paying for that possibility on every other kind of expression
    // statement.
    bool could_be_label = (current_.type == TokenType::Identifier);
    NodePtr expr = parse_expression();

    if (could_be_label && expr->kind == NodeKind::Identifier && check_punct(":")) {
        advance();
        NodePtr body = parse_statement();
        auto node = std::make_unique<LabeledStatementNode>();
        node->line = line;
        node->column = col;
        node->label = static_cast<IdentifierNode*>(expr.get())->name;
        node->body = std::move(body);
        return node;
    }

    consume_semicolon("after an expression statement");
    auto node = std::make_unique<ExpressionStatementNode>();
    node->line = line;
    node->column = col;
    node->expression = std::move(expr);
    return node;
}

NodePtr Parser::parse_variable_declaration() {
    int line = current_.line, col = current_.column;
    std::string kind = current_.lexeme;  // "var" | "let" | "const"
    advance();

    auto node = std::make_unique<VariableDeclarationNode>();
    node->line = line;
    node->column = col;
    node->kind = kind;

    for (;;) {
        auto decl = std::make_unique<VariableDeclaratorNode>();
        decl->line = current_.line;
        decl->column = current_.column;

        if (current_.type != TokenType::Identifier) {
            fail("expected a binding identifier (destructuring patterns are not supported yet)");
        }
        auto id = std::make_unique<IdentifierNode>();
        id->name = current_.lexeme;
        id->line = current_.line;
        id->column = current_.column;
        advance();
        decl->id = std::move(id);

        if (match_punct("=")) {
            decl->init = parse_assignment();
        }
        node->declarations.push_back(std::move(decl));
        if (!match_punct(",")) break;
    }
    return node;
}

NodePtr Parser::parse_if_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'if'
    expect_punct("(", "'(' after 'if'");
    NodePtr test = parse_expression();
    expect_punct(")", "closing ')' for an if-condition");
    NodePtr consequent = parse_statement();

    NodePtr alternate;
    if (current_.type == TokenType::Keyword && current_.lexeme == "else") {
        advance();
        alternate = parse_statement();
    }

    auto node = std::make_unique<IfStatementNode>();
    node->line = line;
    node->column = col;
    node->test = std::move(test);
    node->consequent = std::move(consequent);
    node->alternate = std::move(alternate);
    return node;
}

NodePtr Parser::parse_while_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'while'
    expect_punct("(", "'(' after 'while'");
    NodePtr test = parse_expression();
    expect_punct(")", "closing ')' for a while-condition");
    NodePtr body = parse_statement();

    auto node = std::make_unique<WhileStatementNode>();
    node->line = line;
    node->column = col;
    node->test = std::move(test);
    node->body = std::move(body);
    return node;
}

NodePtr Parser::parse_do_while_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'do'
    NodePtr body = parse_statement();

    if (current_.type == TokenType::Keyword && current_.lexeme == "while") {
        advance();
    } else {
        fail("expected 'while' after a do-while body");
    }
    expect_punct("(", "'(' after 'while'");
    NodePtr test = parse_expression();
    expect_punct(")", "closing ')' for a do-while condition");
    // Real JS always allows the trailing ';' here to be automatically
    // inserted, even without a line terminator; this lexer applies the
    // ordinary consume_semicolon rule instead, a minor, rarely-hit
    // simplification (e.g. `do x++; while(a) do y++; while(b)` on one
    // line would need an explicit ';' here where real JS would not).
    consume_semicolon("after a do-while statement");

    auto node = std::make_unique<DoWhileStatementNode>();
    node->line = line;
    node->column = col;
    node->body = std::move(body);
    node->test = std::move(test);
    return node;
}

NodePtr Parser::parse_for_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'for'
    expect_punct("(", "'(' after 'for'");

    NodePtr init;
    if (!check_punct(";")) {
        // Suppress treating a bare 'in' as a binary operator while parsing
        // just this init clause, so `for (a in b)` isn't misread as a
        // classic for-loop with `a in b` as its (only) clause. Reset again
        // the moment we know which kind of for-loop this is.
        ScopedFlag guard(no_in_, true);
        if (is_declaration_keyword()) {
            init = parse_variable_declaration();
        } else {
            init = parse_expression();
        }
    }

    bool is_in = current_.type == TokenType::Keyword && current_.lexeme == "in";
    // 'of' is contextual (Identifier-typed), unlike 'in'.
    bool is_of = current_.type == TokenType::Identifier && current_.lexeme == "of";

    if (init && (is_in || is_of)) {
        advance();  // 'in' or 'of'
        NodePtr right = is_of ? parse_assignment() : parse_expression();
        expect_punct(")", "closing ')' for a for-in/for-of header");
        NodePtr body = parse_statement();

        if (is_of) {
            auto node = std::make_unique<ForOfStatementNode>();
            node->line = line;
            node->column = col;
            node->left = std::move(init);
            node->right = std::move(right);
            node->body = std::move(body);
            return node;
        }
        auto node = std::make_unique<ForInStatementNode>();
        node->line = line;
        node->column = col;
        node->left = std::move(init);
        node->right = std::move(right);
        node->body = std::move(body);
        return node;
    }

    expect_punct(";", "';' after a for-loop initializer");
    NodePtr test = check_punct(";") ? nullptr : parse_expression();
    expect_punct(";", "';' after a for-loop test");
    NodePtr update = check_punct(")") ? nullptr : parse_expression();
    expect_punct(")", "closing ')' for a for-loop header");
    NodePtr body = parse_statement();

    auto node = std::make_unique<ForStatementNode>();
    node->line = line;
    node->column = col;
    node->init = std::move(init);
    node->test = std::move(test);
    node->update = std::move(update);
    node->body = std::move(body);
    return node;
}

NodePtr Parser::parse_function_declaration() {
    int line = current_.line, col = current_.column;
    advance();  // 'function'

    if (check_punct("*")) {
        fail("generator functions are not supported yet");
    }
    if (current_.type != TokenType::Identifier) {
        fail("expected a function name");
    }
    std::string name = current_.lexeme;
    advance();

    expect_punct("(", "'(' after a function name");
    std::vector<NodePtr> params;
    if (!check_punct(")")) {
        for (;;) {
            if (current_.type != TokenType::Identifier) {
                fail("expected a parameter name (destructuring and default parameters are not supported yet)");
                break;
            }
            auto param = std::make_unique<IdentifierNode>();
            param->name = current_.lexeme;
            param->line = current_.line;
            param->column = current_.column;
            advance();
            params.push_back(std::move(param));
            if (!match_punct(",")) break;
        }
    }
    expect_punct(")", "closing ')' for a parameter list");
    NodePtr body = parse_block_statement();

    auto node = std::make_unique<FunctionDeclarationNode>();
    node->line = line;
    node->column = col;
    node->name = name;
    node->params = std::move(params);
    node->body = std::move(body);
    return node;
}

NodePtr Parser::parse_return_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'return'

    auto node = std::make_unique<ReturnStatementNode>();
    node->line = line;
    node->column = col;
    // Restricted production: a line terminator right after 'return' means
    // no argument (ASI kicks in before whatever comes next).
    if (!check_punct(";") && !check_punct("}") && !at_end() && !current_.newline_before) {
        node->argument = parse_expression();
    }
    consume_semicolon("after a return statement");
    return node;
}

NodePtr Parser::parse_break_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'break'

    auto node = std::make_unique<BreakStatementNode>();
    node->line = line;
    node->column = col;
    if (current_.type == TokenType::Identifier && !current_.newline_before) {
        node->label = current_.lexeme;
        advance();
    }
    consume_semicolon("after a break statement");
    return node;
}

NodePtr Parser::parse_continue_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'continue'

    auto node = std::make_unique<ContinueStatementNode>();
    node->line = line;
    node->column = col;
    if (current_.type == TokenType::Identifier && !current_.newline_before) {
        node->label = current_.lexeme;
        advance();
    }
    consume_semicolon("after a continue statement");
    return node;
}

NodePtr Parser::parse_throw_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'throw'

    if (current_.newline_before) {
        fail("a line terminator is not allowed between 'throw' and its argument");
    }
    auto node = std::make_unique<ThrowStatementNode>();
    node->line = line;
    node->column = col;
    node->argument = parse_expression();
    consume_semicolon("after a throw statement");
    return node;
}

NodePtr Parser::parse_try_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'try'
    NodePtr block = parse_block_statement();

    NodePtr handler;
    NodePtr finalizer;

    if (current_.type == TokenType::Keyword && current_.lexeme == "catch") {
        advance();
        auto clause = std::make_unique<CatchClauseNode>();
        clause->line = current_.line;
        clause->column = current_.column;
        if (match_punct("(")) {
            if (current_.type != TokenType::Identifier) {
                fail("expected a catch parameter name (destructuring is not supported yet)");
            }
            auto param = std::make_unique<IdentifierNode>();
            param->name = current_.lexeme;
            param->line = current_.line;
            param->column = current_.column;
            advance();
            clause->param = std::move(param);
            expect_punct(")", "closing ')' for a catch parameter");
        }
        clause->body = parse_block_statement();
        handler = std::move(clause);
    }

    if (current_.type == TokenType::Keyword && current_.lexeme == "finally") {
        advance();
        finalizer = parse_block_statement();
    }

    if (!handler && !finalizer) {
        fail("expected 'catch' or 'finally' after a try block");
    }

    auto node = std::make_unique<TryStatementNode>();
    node->line = line;
    node->column = col;
    node->block = std::move(block);
    node->handler = std::move(handler);
    node->finalizer = std::move(finalizer);
    return node;
}

NodePtr Parser::parse_switch_statement() {
    int line = current_.line, col = current_.column;
    advance();  // 'switch'
    expect_punct("(", "'(' after 'switch'");
    NodePtr discriminant = parse_expression();
    expect_punct(")", "closing ')' for a switch discriminant");
    expect_punct("{", "'{' to start a switch body");

    auto node = std::make_unique<SwitchStatementNode>();
    node->line = line;
    node->column = col;
    node->discriminant = std::move(discriminant);

    bool seen_default = false;
    while (!check_punct("}") && !at_end()) {
        auto switch_case = std::make_unique<SwitchCaseNode>();
        switch_case->line = current_.line;
        switch_case->column = current_.column;

        if (current_.type == TokenType::Keyword && current_.lexeme == "case") {
            advance();
            switch_case->test = parse_expression();
        } else if (current_.type == TokenType::Keyword && current_.lexeme == "default") {
            advance();
            if (seen_default) fail("a switch may only have one 'default' clause");
            seen_default = true;
        } else {
            fail("expected 'case' or 'default' in a switch body");
            break;
        }
        expect_punct(":", "':' after a case/default label");

        while (!check_punct("}") &&
               !(current_.type == TokenType::Keyword && (current_.lexeme == "case" || current_.lexeme == "default")) &&
               !at_end()) {
            long before = token_count_;
            switch_case->consequent.push_back(parse_statement());
            if (token_count_ == before && !at_end()) advance();
        }
        node->cases.push_back(std::move(switch_case));
    }
    expect_punct("}", "closing '}' for a switch body");
    return node;
}

}  // namespace archjs
