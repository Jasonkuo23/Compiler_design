#ifndef __AST_FUNCTION_NODE_H
#define __AST_FUNCTION_NODE_H

#include <vector>
#include <string> 

#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include "AST/CompoundStatement.hpp"
#include "visitor/AstNodeVisitor.hpp"

class FunctionNode : public AstNode {
  public:
    FunctionNode(const uint32_t line, const uint32_t col, const char *p_name,
                  const char *re_type, std::vector<DeclNode *> *decl,
                  CompoundStatementNode *comp_stmt
                 /* TODO: name, declarations, return type,
                  *       compound statement (optional) */);
    ~FunctionNode() = default;

    void print() override;
    void accept(AstNodeVisitor &p_visitor) override;
    void visitChildNodes(AstNodeVisitor &p_visitor);

  private:
    // TODO: name, declarations, return type, compound statement
    std::string name;
    std::string r_type;
    std::vector<DeclNode *> *decls;
    CompoundStatementNode *comp_stmts;
};

#endif
