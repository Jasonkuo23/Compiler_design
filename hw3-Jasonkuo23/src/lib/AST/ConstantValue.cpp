#include "AST/ConstantValue.hpp"

// TODO
ConstantValueNode::ConstantValueNode(const uint32_t line, const uint32_t col, 
                                     Const_value const_v)
    : ExpressionNode{line, col}, const_val(const_v) {}

// TODO: You may use code snippets in AstDumper.cpp
void ConstantValueNode::print() {}

void ConstantValueNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

const char *ConstantValueNode::getCstringValue() const {
    if (const_val.is_int) {
        return std::to_string(const_val.int_v).c_str();
    } 
    else if (const_val.is_float) {
        return std::to_string(const_val.float_v).c_str();
    } 
    else if (const_val.is_bool) {
        return const_val.bool_v ? "true" : "false";
    } 
    else if (const_val.is_string) {
        return const_val.string_v;
    }
}
