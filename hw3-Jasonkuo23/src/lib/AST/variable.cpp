#include <string>

#include "AST/variable.hpp"

// TODO
VariableNode::VariableNode(const uint32_t line, const uint32_t col, 
                           const char *p_name, const char *p_type,
                           ConstantValueNode *p_constant)
    : AstNode{line, col}, name(p_name), type(p_type), constant(p_constant) {}

// TODO: You may use code snippets in AstDumper.cpp
void VariableNode::print() {}

void VariableNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}
void VariableNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (constant) {
        constant->accept(p_visitor);
    }
}

const char *VariableNode::getType() {
    return type;
}
const char *VariableNode::getNameCString() const {
    return name;
}
