#ifndef AST_EXPRESSION_NODE_H
#define AST_EXPRESSION_NODE_H

#include "AST/ast.hpp"
#include "AST/PType.hpp"

class ExpressionNode : public AstNode {
  public:
    ~ExpressionNode() = default;
    ExpressionNode(const uint32_t line, const uint32_t col)
        : AstNode{line, col} {}

    void setType(PTypeSharedPtr p_type) { type = p_type; }
    void setArrayType(PTypeSharedPtr p_type) { arr_type = p_type; }
    PTypeSharedPtr getType() const { return type; }
    PTypeSharedPtr getArrayType() const { return arr_type; }
  protected:
    // for carrying type of result of an expression
    // TODO: for next assignment
    PTypeSharedPtr type = nullptr;
    PTypeSharedPtr arr_type = nullptr;
};

#endif
