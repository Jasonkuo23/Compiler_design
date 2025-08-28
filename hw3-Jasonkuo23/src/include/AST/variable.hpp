#ifndef __AST_VARIABLE_NODE_H
#define __AST_VARIABLE_NODE_H

#include <string>

#include "AST/ast.hpp"
#include "AST/ConstantValue.hpp"
#include "visitor/AstNodeVisitor.hpp"

class VariableNode : public AstNode {
  public:
    VariableNode(const uint32_t line, const uint32_t col, const char *p_name,
                  const char *p_type, ConstantValueNode *p_constant
                 /* TODO: variable name, type, constant value */);
    ~VariableNode() = default;

    void print() override;
    void accept(AstNodeVisitor &p_visitor) override;
    void visitChildNodes(AstNodeVisitor &p_visitor);
    const char *getType();
    const char *getNameCString() const;
    const char *name;
    const char *type;
    ConstantValueNode *constant;

    // TODO: variable name, type, constant value
    

};

#endif
