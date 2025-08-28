#ifndef __AST_BINARY_OPERATOR_NODE_H
#define __AST_BINARY_OPERATOR_NODE_H

#include "AST/expression.hpp"

#include <memory>

class BinaryOperatorNode : public ExpressionNode {
  public:
    BinaryOperatorNode(const uint32_t line, const uint32_t col, Binary_op op, 
                        std::unique_ptr<ExpressionNode> left, std::unique_ptr<ExpressionNode> right
                       /* TODO: operator, expressions */);
    ~BinaryOperatorNode() = default;

    void print() override;

  private:
    // TODO: operator, expressions
    Binary_op op;
    std::unique_ptr<ExpressionNode> left;
    std::unique_ptr<ExpressionNode> right;
};

#endif
