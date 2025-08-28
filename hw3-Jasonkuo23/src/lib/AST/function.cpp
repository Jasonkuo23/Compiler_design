#include "AST/function.hpp"

// TODO
FunctionNode::FunctionNode(const uint32_t line, const uint32_t col, 
                           const char *p_name, const char *re_type,
                           std::vector<DeclNode *> *decl,
                           CompoundStatementNode *comp_stmt)
    : AstNode{line, col}, name(p_name), r_type(re_type), decls(decl), comp_stmts(comp_stmt) {}

// TODO: You may use code snippets in AstDumper.cpp
void FunctionNode::print() {}

void FunctionNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void FunctionNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    for(auto &de : *decls) {
        de->accept(p_visitor);
    }
    if(comp_stmts != NULL) comp_stmts->accept(p_visitor);
}