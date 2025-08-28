#include "AST/if.hpp"

// TODO
IfNode::IfNode(const uint32_t line, const uint32_t col, 
                ExpressionNode *p_cond,
                CompoundStatementNode *p_body_stmt,
                CompoundStatementNode *p_else_stmt)
    : AstNode{line, col}, cond(p_cond), body_stmt(p_body_stmt), else_stmt(p_else_stmt) {}

// TODO: You may use code snippets in AstDumper.cpp
void IfNode::print() {}

void IfNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void IfNode::visitChildNodes(AstNodeVisitor &p_visitor) {

    if (cond) {
        cond->accept(p_visitor);
    }
    if (body_stmt) {
        body_stmt->accept(p_visitor);
    }
    if (else_stmt) {
        else_stmt->accept(p_visitor);
    }
}
