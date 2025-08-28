#ifndef SEMANTIC_SYMBOL_MANAGER_HPP
#define SEMANTIC_SYMBOL_MANAGER_HPP

#include "sema/SymbolTable.hpp"

#include <vector>
#include <string>

class SymbolManager {
    public:
        SymbolManager() {};
        ~SymbolManager() = default;
        SymbolTable *getCurrentTable() { return tables.back(); }
        SymbolEntry *lookup(char *name);
        SymbolEntry *tlookup(char *name);
        uint8_t getCurrentLevel() { return level; }
        void pushLoop(char *loop);
        int checkLoop(const char *loop);
        int checkLoopVar(const char *loop_var);
        void pushLoopVar(const char *loop_var) { loops_var.push_back(loop_var); }
        void popLoopVar() { loops_var.pop_back(); }
        void pushScope(SymbolTable *new_scope);
        void popScope();
    
    private:
        std::vector<SymbolTable *> tables;
        std::vector<char *> loops;
        std::vector<const char *> loops_var;
        uint8_t level = 0;
};

#endif