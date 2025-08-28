#include "AST/BinaryOperator.hpp"

// TODO
BinaryOperatorNode::BinaryOperatorNode(const uint32_t line, const uint32_t col, Binary_op op, 
                                        std::unique_ptr<ExpressionNode> left, std::unique_ptr<ExpressionNode> right)
    : ExpressionNode{line, col} {}

// TODO: You may use code snippets in AstDumper.cpp
void BinaryOperatorNode::print() {}

// void BinaryOperatorNode::visitChildNodes(AstNodeVisitor &p_visitor) {
//     // TODO
// }
