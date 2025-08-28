#include "AST/UnaryOperator.hpp"

// TODO
UnaryOperatorNode::UnaryOperatorNode(const uint32_t line, const uint32_t col, 
                                   Unary_op op, ExpressionNode *expr)   
    : ExpressionNode{line, col} {}

// TODO: You may use code snippets in AstDumper.cpp
void UnaryOperatorNode::print() {}

// void UnaryOperatorNode::visitChildNodes(AstNodeVisitor &p_visitor) {
//     // TODO
// }
