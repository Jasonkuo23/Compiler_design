#include "AST/print.hpp"

// TODO
PrintNode::PrintNode(const uint32_t line, const uint32_t col, 
                     ExpressionNode *expr)
    : AstNode{line, col} {}

// TODO: You may use code snippets in AstDumper.cpp
void PrintNode::print() {}

void PrintNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void PrintNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (expr) {
        expr->accept(p_visitor);
    }
}
