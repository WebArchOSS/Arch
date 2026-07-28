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
// they need their own check alongside the Punctuator one.
std::string current_binary_op(const Token& tok) {
    if (tok.type == TokenType::Punctuator && binary_precedence(tok.lexeme) >= 0) return tok.lexeme;
    if (tok.type == TokenType::Keyword && (tok.lexeme == "in" || tok.lexeme == "instanceof")) return tok.lexeme;
    return "";
}

bool is_assignment_operator(const std::string& op) {
    static const std::unordered_set<std::string> ops = {
        "=", "+=", "-=", "*=", "/=", "%=", "**=", "<<=", ">>=", ">>>=",
        "&=", "|=", "^=", "&&=", "||=", "?\?=",
    };
    return ops.count(op) > 0;
}

}  // namespace

Parser::Parser(std::string source) : lexer_(std::move(source)) { advance(); }

void Parser::advance() { current_ = lexer_.next(); }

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
        std::string op = current_binary_op(current_);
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
        } else if (check_punct("[")) {
            advance();
            auto node = std::make_unique<MemberExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->computed = true;
            node->property = parse_expression();
            expect_punct("]", "closing ']' for computed member access");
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
        } else if (check_punct("[")) {
            advance();
            auto node = std::make_unique<MemberExpressionNode>();
            node->line = base->line;
            node->column = base->column;
            node->computed = true;
            node->property = parse_expression();
            expect_punct("]", "closing ']' for computed member access");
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
                node->property = parse_expression();
                expect_punct("]", "closing ']' for computed member access");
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

std::vector<NodePtr> Parser::parse_arguments() {
    std::vector<NodePtr> args;
    expect_punct("(", "'(' to start an argument list");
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

}  // namespace archjs
