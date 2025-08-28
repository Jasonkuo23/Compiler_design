#ifndef AST_PROGRAM_NODE_H
#define AST_PROGRAM_NODE_H

#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include "AST/function.hpp"
#include "AST/CompoundStatement.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <string>
#include <vector>
#include <memory>

class ProgramNode final : public AstNode {
  private:
    std::string name;
    // TODO: return type, declarations, functions, compound statement
    std::string r_type;
    std::vector<DeclNode *> *decls;
    std::vector<FunctionNode *> *funcs;
    CompoundStatementNode *body;

  public:
    ~ProgramNode() = default;
    ProgramNode(const uint32_t line, const uint32_t col,
                const char *const p_name,
                CompoundStatementNode *body
                /* TODO: return type, declarations, functions,
                 *       compound statement */);

    // visitor pattern version:
    const char *getNameCString() const;
    void print() override;
    void accept(AstNodeVisitor &p_visitor) override;
    void visitChildNodes(AstNodeVisitor &p_visitor);
    
};

#endif
