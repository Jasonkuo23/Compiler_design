#include "AST/FunctionInvocation.hpp"

// TODO
FunctionInvocationNode::FunctionInvocationNode(const uint32_t line, const uint32_t col, const char *p_name,
                                                std::vector<ExpressionNode *> *p_expr)
    : ExpressionNode{line, col}, name(p_name), exprs(p_expr) {}

// TODO: You may use code snippets in AstDumper.cpp
void FunctionInvocationNode::print() {}

void FunctionInvocationNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

const char *FunctionInvocationNode::getNameCString() const {
    return name.c_str();
}

void FunctionInvocationNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    for (auto &expr : *exprs) {
        expr->accept(p_visitor);
    }
}
