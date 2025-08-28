#include "AST/while.hpp"

// TODO
WhileNode::WhileNode(const uint32_t line, const uint32_t col, 
                    ExpressionNode *p_cond,
                    CompoundStatementNode *p_body_stmt)
    : AstNode{line, col}, cond(p_cond),  body_stmt(p_body_stmt){}

// TODO: You may use code snippets in AstDumper.cpp
void WhileNode::print() {}

void WhileNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void WhileNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (cond) {
        cond->accept(p_visitor);
    }
    if (body_stmt) {
        body_stmt->accept(p_visitor);
    }
}
