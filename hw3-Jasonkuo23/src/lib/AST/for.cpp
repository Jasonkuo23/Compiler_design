#include "AST/for.hpp"

// TODO
ForNode::ForNode(const uint32_t line, const uint32_t col, 
             DeclNode *p_decl,
             ExpressionNode *p_init_stmt,
             ConstantValueNode *p_cond,
             CompoundStatementNode *p_body)
    : AstNode{line, col}, decl(p_decl),  init_stmt(p_init_stmt), cond(p_cond), body(p_body) {}

// TODO: You may use code snippets in AstDumper.cpp
void ForNode::print() {}

void ForNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}
void ForNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (decl) {
        decl->accept(p_visitor);
    }
    if (init_stmt) {
        init_stmt->accept(p_visitor);
    }
    if (cond) {
        cond->accept(p_visitor);
    }
    if (body) {
        body->accept(p_visitor);
    }
}
