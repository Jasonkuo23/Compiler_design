#ifndef __AST_FOR_NODE_H
#define __AST_FOR_NODE_H

#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include "AST/expression.hpp"
#include "AST/ConstantValue.hpp"
#include "AST/CompoundStatement.hpp"
#include "visitor/AstNodeVisitor.hpp"


class ForNode : public AstNode {
  public:
    ForNode(const uint32_t line, const uint32_t col, 
            DeclNode *p_decl,
            ExpressionNode *p_init_stmt,
            ConstantValueNode *p_cond,
            CompoundStatementNode *p_body
            /* TODO: declaration, assignment, expression,
             *       compound statement */);
    ~ForNode() = default;

    void print() override;
    void accept(AstNodeVisitor &p_visitor) override;
    void visitChildNodes(AstNodeVisitor &p_visitor);

  private:
    // TODO: declaration, assignment, expression, compound statement
    DeclNode *decl;
    ExpressionNode *init_stmt;
    ConstantValueNode *cond;
    CompoundStatementNode *body;
};

#endif
