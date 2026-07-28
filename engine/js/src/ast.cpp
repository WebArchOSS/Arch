#include "archjs/ast.h"

#include <sstream>

namespace archjs {

namespace {

std::string escape_for_dump(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        if (c == '\n') { out += "\\n"; continue; }
        out += c;
    }
    return out;
}

void dump_indent(std::ostringstream& out, int indent) {
    for (int i = 0; i < indent; i++) out << "  ";
}

void dump_node(std::ostringstream& out, const Node* node, int indent);

void dump_child(std::ostringstream& out, const char* label, const Node* child, int indent) {
    out << "\n";
    dump_indent(out, indent + 1);
    out << label << ": ";
    if (child == nullptr) {
        out << "<hole>";
    } else {
        dump_node(out, child, indent + 1);
    }
}

void dump_node(std::ostringstream& out, const Node* node, int indent) {
    if (node == nullptr) {
        out << "<null>";
        return;
    }

    switch (node->kind) {
        case NodeKind::NumericLiteral: {
            auto* n = static_cast<const NumericLiteralNode*>(node);
            out << n->value << (n->is_big_int ? "n" : "");
            return;
        }
        case NodeKind::StringLiteral: {
            auto* n = static_cast<const StringLiteralNode*>(node);
            out << "\"" << escape_for_dump(n->value) << "\"";
            return;
        }
        case NodeKind::BooleanLiteral: {
            auto* n = static_cast<const BooleanLiteralNode*>(node);
            out << (n->value ? "true" : "false");
            return;
        }
        case NodeKind::NullLiteral:
            out << "null";
            return;
        case NodeKind::Identifier: {
            auto* n = static_cast<const IdentifierNode*>(node);
            out << n->name;
            return;
        }
        case NodeKind::RegexLiteral: {
            auto* n = static_cast<const RegexLiteralNode*>(node);
            out << "/" << n->pattern << "/" << n->flags;
            return;
        }
        case NodeKind::TemplateLiteral: {
            auto* n = static_cast<const TemplateLiteralNode*>(node);
            out << "(template";
            for (size_t i = 0; i < n->quasis.size(); i++) {
                out << "\n";
                dump_indent(out, indent + 1);
                out << "quasi: \"" << escape_for_dump(n->quasis[i]) << "\"";
                if (i < n->expressions.size()) {
                    dump_child(out, "expr", n->expressions[i].get(), indent);
                }
            }
            out << ")";
            return;
        }
        case NodeKind::ArrayExpression: {
            auto* n = static_cast<const ArrayExpressionNode*>(node);
            out << "(array";
            for (const auto& el : n->elements) dump_child(out, "elem", el.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::SpreadElement: {
            auto* n = static_cast<const SpreadElementNode*>(node);
            out << "(spread";
            dump_child(out, "arg", n->argument.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::Property: {
            auto* n = static_cast<const PropertyNode*>(node);
            if (n->spread) {
                auto* spread = static_cast<const SpreadElementNode*>(n->spread.get());
                out << "(spread";
                dump_child(out, "arg", spread->argument.get(), indent);
                out << ")";
                return;
            }
            out << "(prop" << (n->computed ? " computed" : "") << (n->shorthand ? " shorthand" : "");
            dump_child(out, "key", n->key.get(), indent);
            dump_child(out, "value", n->value.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ObjectExpression: {
            auto* n = static_cast<const ObjectExpressionNode*>(node);
            out << "(object";
            for (const auto& p : n->properties) dump_child(out, "prop", p.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::UnaryExpression: {
            auto* n = static_cast<const UnaryExpressionNode*>(node);
            out << "(unary " << n->op;
            dump_child(out, "arg", n->argument.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::UpdateExpression: {
            auto* n = static_cast<const UpdateExpressionNode*>(node);
            out << "(update " << n->op << (n->prefix ? " prefix" : " postfix");
            dump_child(out, "arg", n->argument.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::BinaryExpression: {
            auto* n = static_cast<const BinaryExpressionNode*>(node);
            out << "(binary " << n->op;
            dump_child(out, "left", n->left.get(), indent);
            dump_child(out, "right", n->right.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::LogicalExpression: {
            auto* n = static_cast<const LogicalExpressionNode*>(node);
            out << "(logical " << n->op;
            dump_child(out, "left", n->left.get(), indent);
            dump_child(out, "right", n->right.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::AssignmentExpression: {
            auto* n = static_cast<const AssignmentExpressionNode*>(node);
            out << "(assign " << n->op;
            dump_child(out, "left", n->left.get(), indent);
            dump_child(out, "right", n->right.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ConditionalExpression: {
            auto* n = static_cast<const ConditionalExpressionNode*>(node);
            out << "(cond";
            dump_child(out, "test", n->test.get(), indent);
            dump_child(out, "then", n->consequent.get(), indent);
            dump_child(out, "else", n->alternate.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::SequenceExpression: {
            auto* n = static_cast<const SequenceExpressionNode*>(node);
            out << "(seq";
            for (const auto& e : n->expressions) dump_child(out, "expr", e.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::CallExpression: {
            auto* n = static_cast<const CallExpressionNode*>(node);
            out << "(call" << (n->optional ? " optional" : "");
            dump_child(out, "callee", n->callee.get(), indent);
            for (const auto& a : n->arguments) dump_child(out, "arg", a.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::NewExpression: {
            auto* n = static_cast<const NewExpressionNode*>(node);
            out << "(new";
            dump_child(out, "callee", n->callee.get(), indent);
            for (const auto& a : n->arguments) dump_child(out, "arg", a.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::MemberExpression: {
            auto* n = static_cast<const MemberExpressionNode*>(node);
            out << "(member" << (n->computed ? " computed" : "") << (n->optional ? " optional" : "");
            dump_child(out, "object", n->object.get(), indent);
            dump_child(out, "property", n->property.get(), indent);
            out << ")";
            return;
        }

        case NodeKind::Program: {
            auto* n = static_cast<const ProgramNode*>(node);
            out << "(program";
            for (const auto& s : n->body) dump_child(out, "stmt", s.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ExpressionStatement: {
            auto* n = static_cast<const ExpressionStatementNode*>(node);
            out << "(expr-stmt";
            dump_child(out, "expr", n->expression.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::BlockStatement: {
            auto* n = static_cast<const BlockStatementNode*>(node);
            out << "(block";
            for (const auto& s : n->body) dump_child(out, "stmt", s.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::EmptyStatement:
            out << "(empty)";
            return;
        case NodeKind::VariableDeclarator: {
            auto* n = static_cast<const VariableDeclaratorNode*>(node);
            out << "(declarator";
            dump_child(out, "id", n->id.get(), indent);
            if (n->init) dump_child(out, "init", n->init.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::VariableDeclaration: {
            auto* n = static_cast<const VariableDeclarationNode*>(node);
            out << "(var-decl " << n->kind;
            for (const auto& d : n->declarations) dump_child(out, "decl", d.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::IfStatement: {
            auto* n = static_cast<const IfStatementNode*>(node);
            out << "(if";
            dump_child(out, "test", n->test.get(), indent);
            dump_child(out, "then", n->consequent.get(), indent);
            if (n->alternate) dump_child(out, "else", n->alternate.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::WhileStatement: {
            auto* n = static_cast<const WhileStatementNode*>(node);
            out << "(while";
            dump_child(out, "test", n->test.get(), indent);
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::DoWhileStatement: {
            auto* n = static_cast<const DoWhileStatementNode*>(node);
            out << "(do-while";
            dump_child(out, "body", n->body.get(), indent);
            dump_child(out, "test", n->test.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ForStatement: {
            auto* n = static_cast<const ForStatementNode*>(node);
            out << "(for";
            if (n->init) dump_child(out, "init", n->init.get(), indent);
            if (n->test) dump_child(out, "test", n->test.get(), indent);
            if (n->update) dump_child(out, "update", n->update.get(), indent);
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ForInStatement: {
            auto* n = static_cast<const ForInStatementNode*>(node);
            out << "(for-in";
            dump_child(out, "left", n->left.get(), indent);
            dump_child(out, "right", n->right.get(), indent);
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ForOfStatement: {
            auto* n = static_cast<const ForOfStatementNode*>(node);
            out << "(for-of";
            dump_child(out, "left", n->left.get(), indent);
            dump_child(out, "right", n->right.get(), indent);
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::FunctionDeclaration: {
            auto* n = static_cast<const FunctionDeclarationNode*>(node);
            out << "(function " << n->name;
            for (const auto& p : n->params) dump_child(out, "param", p.get(), indent);
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::ReturnStatement: {
            auto* n = static_cast<const ReturnStatementNode*>(node);
            out << "(return";
            if (n->argument) dump_child(out, "arg", n->argument.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::BreakStatement: {
            auto* n = static_cast<const BreakStatementNode*>(node);
            out << "(break" << (n->label.empty() ? "" : " " + n->label) << ")";
            return;
        }
        case NodeKind::ContinueStatement: {
            auto* n = static_cast<const ContinueStatementNode*>(node);
            out << "(continue" << (n->label.empty() ? "" : " " + n->label) << ")";
            return;
        }
        case NodeKind::ThrowStatement: {
            auto* n = static_cast<const ThrowStatementNode*>(node);
            out << "(throw";
            dump_child(out, "arg", n->argument.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::CatchClause: {
            auto* n = static_cast<const CatchClauseNode*>(node);
            out << "(catch";
            if (n->param) dump_child(out, "param", n->param.get(), indent);
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::TryStatement: {
            auto* n = static_cast<const TryStatementNode*>(node);
            out << "(try";
            dump_child(out, "block", n->block.get(), indent);
            if (n->handler) dump_child(out, "handler", n->handler.get(), indent);
            if (n->finalizer) dump_child(out, "finally", n->finalizer.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::SwitchCase: {
            auto* n = static_cast<const SwitchCaseNode*>(node);
            out << "(case";
            if (n->test) dump_child(out, "test", n->test.get(), indent);
            for (const auto& s : n->consequent) dump_child(out, "stmt", s.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::SwitchStatement: {
            auto* n = static_cast<const SwitchStatementNode*>(node);
            out << "(switch";
            dump_child(out, "discriminant", n->discriminant.get(), indent);
            for (const auto& c : n->cases) dump_child(out, "case", c.get(), indent);
            out << ")";
            return;
        }
        case NodeKind::LabeledStatement: {
            auto* n = static_cast<const LabeledStatementNode*>(node);
            out << "(labeled " << n->label;
            dump_child(out, "body", n->body.get(), indent);
            out << ")";
            return;
        }
    }
}

}  // namespace

std::string dump(const Node* node, int indent) {
    std::ostringstream out;
    dump_node(out, node, indent);
    return out.str();
}

}  // namespace archjs
