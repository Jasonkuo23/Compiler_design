#include "AST/return.hpp"

// TODO
ReturnNode::ReturnNode(const uint32_t line, const uint32_t col, 
                        ExpressionNode *p_expr)
    : AstNode{line, col}, expr(p_expr) {}

// TODO: You may use code snippets in AstDumper.cpp
void ReturnNode::print() {}

void ReturnNode::accept(AstNodeVisitor &visitor) {
    visitor.visit(*this);
}
void ReturnNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (expr) {
        expr->accept(p_visitor);
    }
}
