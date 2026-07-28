#pragma once

#include <memory>
#include <string>
#include <vector>

namespace archjs {

// Expression-only for now: statements, functions, and classes are a
// separate follow-up piece. See parser.h for what Parser::parse_expression
// actually covers.
enum class NodeKind {
    NumericLiteral,
    StringLiteral,
    BooleanLiteral,
    NullLiteral,
    Identifier,
    TemplateLiteral,
    RegexLiteral,
    ArrayExpression,
    ObjectExpression,
    Property,
    SpreadElement,
    UnaryExpression,
    UpdateExpression,
    BinaryExpression,
    LogicalExpression,
    AssignmentExpression,
    ConditionalExpression,
    SequenceExpression,
    CallExpression,
    NewExpression,
    MemberExpression,
};

struct Node {
    NodeKind kind;
    int line = 0;
    int column = 0;
    virtual ~Node() = default;

protected:
    explicit Node(NodeKind k) : kind(k) {}
};

using NodePtr = std::unique_ptr<Node>;

struct NumericLiteralNode : Node {
    double value = 0.0;
    bool is_big_int = false;
    NumericLiteralNode() : Node(NodeKind::NumericLiteral) {}
};

struct StringLiteralNode : Node {
    std::string value;
    StringLiteralNode() : Node(NodeKind::StringLiteral) {}
};

struct BooleanLiteralNode : Node {
    bool value = false;
    BooleanLiteralNode() : Node(NodeKind::BooleanLiteral) {}
};

struct NullLiteralNode : Node {
    NullLiteralNode() : Node(NodeKind::NullLiteral) {}
};

struct IdentifierNode : Node {
    std::string name;
    IdentifierNode() : Node(NodeKind::Identifier) {}
};

// One quasi (literal chunk) per expression, always one more quasi than
// expressions, matching Token::template_parts. Expressions were parsed by
// recursively lexing and parsing each substitution's raw source text.
struct TemplateLiteralNode : Node {
    std::vector<std::string> quasis;
    std::vector<NodePtr> expressions;
    TemplateLiteralNode() : Node(NodeKind::TemplateLiteral) {}
};

struct RegexLiteralNode : Node {
    std::string pattern;
    std::string flags;
    RegexLiteralNode() : Node(NodeKind::RegexLiteral) {}
};

// A null entry in elements represents an elision (a hole), e.g. the middle
// slot in `[1, , 3]`.
struct ArrayExpressionNode : Node {
    std::vector<NodePtr> elements;
    ArrayExpressionNode() : Node(NodeKind::ArrayExpression) {}
};

// { ...argument } inside an array or object literal, or ...argument as a
// call argument.
struct SpreadElementNode : Node {
    NodePtr argument;
    SpreadElementNode() : Node(NodeKind::SpreadElement) {}
};

// One key: value entry in an object literal, or a SpreadElement standing
// in for one (in which case key and value are both null and use
// spread instead).
struct PropertyNode : Node {
    NodePtr key;    // Identifier, StringLiteral, NumericLiteral, or a
                    // computed expression when computed is true
    NodePtr value;
    NodePtr spread;  // set instead of key/value for ...expr in an object
    bool computed = false;
    bool shorthand = false;
    PropertyNode() : Node(NodeKind::Property) {}
};

struct ObjectExpressionNode : Node {
    std::vector<NodePtr> properties;  // each element is a PropertyNode
    ObjectExpressionNode() : Node(NodeKind::ObjectExpression) {}
};

// !x, ~x, +x, -x, typeof x, void x, delete x. Always prefix.
struct UnaryExpressionNode : Node {
    std::string op;
    NodePtr argument;
    UnaryExpressionNode() : Node(NodeKind::UnaryExpression) {}
};

// ++x, x++, --x, x--.
struct UpdateExpressionNode : Node {
    std::string op;
    NodePtr argument;
    bool prefix = false;
    UpdateExpressionNode() : Node(NodeKind::UpdateExpression) {}
};

// Arithmetic, relational, equality, bitwise, and shift operators, plus
// `in` and `instanceof`.
struct BinaryExpressionNode : Node {
    std::string op;
    NodePtr left;
    NodePtr right;
    BinaryExpressionNode() : Node(NodeKind::BinaryExpression) {}
};

// &&, ||, ??. Kept distinct from BinaryExpression because these
// short-circuit: an evaluator must not evaluate the right side eagerly.
struct LogicalExpressionNode : Node {
    std::string op;
    NodePtr left;
    NodePtr right;
    LogicalExpressionNode() : Node(NodeKind::LogicalExpression) {}
};

// =, +=, -=, ..., &&=, ||=, ??=.
struct AssignmentExpressionNode : Node {
    std::string op;
    NodePtr left;
    NodePtr right;
    AssignmentExpressionNode() : Node(NodeKind::AssignmentExpression) {}
};

// test ? consequent : alternate
struct ConditionalExpressionNode : Node {
    NodePtr test;
    NodePtr consequent;
    NodePtr alternate;
    ConditionalExpressionNode() : Node(NodeKind::ConditionalExpression) {}
};

// a, b, c (the comma operator)
struct SequenceExpressionNode : Node {
    std::vector<NodePtr> expressions;
    SequenceExpressionNode() : Node(NodeKind::SequenceExpression) {}
};

struct CallExpressionNode : Node {
    NodePtr callee;
    std::vector<NodePtr> arguments;  // may contain SpreadElement entries
    bool optional = false;           // callee?.(...)
    CallExpressionNode() : Node(NodeKind::CallExpression) {}
};

struct NewExpressionNode : Node {
    NodePtr callee;
    std::vector<NodePtr> arguments;
    NewExpressionNode() : Node(NodeKind::NewExpression) {}
};

// object.property or object[property]. property is an Identifier when
// !computed, an arbitrary expression when computed.
struct MemberExpressionNode : Node {
    NodePtr object;
    NodePtr property;
    bool computed = false;
    bool optional = false;  // object?.property or object?.[property]
    MemberExpressionNode() : Node(NodeKind::MemberExpression) {}
};

// Renders a node and its children as an indented s-expression, for manual
// inspection (see tools/parse_main.cpp) and for tests that want a compact
// way to assert on shape.
std::string dump(const Node* node, int indent = 0);

}  // namespace archjs
