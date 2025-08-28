#include "AST/ast.hpp"
#include "AST/program.hpp"
#include <vector>

// TODO
ProgramNode::ProgramNode(const uint32_t line, const uint32_t col,
                         const char *const p_name,
                         CompoundStatementNode *p_body)
    : AstNode{line, col}, name(p_name), body(p_body) {}

// visitor pattern version: 
const char *ProgramNode::getNameCString() const { return name.c_str(); }

void ProgramNode::print() {
    // TODO
    // outputIndentationSpace();

    std::printf("program <line: %u, col: %u> %s %s\n",
                location.line, location.col,
                name.c_str(), "void");

    // TODO
    // incrementIndentation();
    // visitChildNodes();
    // decrementIndentation();
}

void ProgramNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void ProgramNode::visitChildNodes(AstNodeVisitor &p_visitor) { // visitor pattern version

    if(body) body->accept(p_visitor);
}
