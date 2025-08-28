#include "AST/assignment.hpp"

// TODO
AssignmentNode::AssignmentNode(const uint32_t line, const uint32_t col, 
                               VariableReferenceNode *var_ref, ExpressionNode *expr)
    : AstNode{line, col}, var_refer(var_ref), exprs(expr) {}

// TODO: You may use code snippets in AstDumper.cpp
void AssignmentNode::print() {}

void AssignmentNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void AssignmentNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (var_refer) {
        var_refer->accept(p_visitor);
    }
    if (exprs) {
        exprs->accept(p_visitor);
    }
}
