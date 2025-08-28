#ifndef __AST_ASSIGNMENT_NODE_H
#define __AST_ASSIGNMENT_NODE_H

#include "AST/ast.hpp"
#include "AST/VariableReference.hpp"
#include "AST/expression.hpp"
#include "visitor/AstNodeVisitor.hpp"

class AssignmentNode : public AstNode {
  public:
    AssignmentNode(const uint32_t line, const uint32_t col, 
                    VariableReferenceNode *var_ref, ExpressionNode *expr
                   /* TODO: variable reference, expression */);
    ~AssignmentNode() = default;

    void print() override;
    void visitChildNodes(AstNodeVisitor &p_visitor);
    void accept(AstNodeVisitor &p_visitor) override;

  private:
    // TODO: variable reference, expression
    VariableReferenceNode *var_refer;
    ExpressionNode *exprs;
};

#endif
