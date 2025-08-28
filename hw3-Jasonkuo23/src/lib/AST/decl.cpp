#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include <vector>

// TODO
DeclNode::DeclNode(const uint32_t line, const uint32_t col, 
                     std::vector<VariableNode *> *vari)
    : AstNode{line, col}, varis(vari) {}

// TODO: You may use code snippets in AstDumper.cpp
void DeclNode::print() {}

void DeclNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void DeclNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    if (varis) {
        for(auto &var : *varis) {
            var->accept(p_visitor);
        }
    }
}
