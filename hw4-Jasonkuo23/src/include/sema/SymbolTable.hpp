#ifndef SEMA_SYMBOL_TABLE_HPP
#define SEMA_SYMBOL_TABLE_HPP

#include "sema/SymbolEntry.hpp"

#include <vector>
#include <string>

class SymbolTable {
    public:
        SymbolTable() { level = 0; }
        SymbolTable(uint8_t p_level) { level = p_level; }
        ~SymbolTable() = default;

        std::string debug;

        void addSymbol(SymbolEntry &entry);
        void dumpSymbol();
        SymbolEntry *lookup(char *name);
        void dumpDemarcation(const char chr);
        int checkRedeclaration(const char *name);
        SymbolEntry *get_current_symbol() { return &entries.back(); }
        uint8_t getLevel() { return level; }
        void pushDeclError(const char *name) { decl_error.push_back(name); }

        bool checkDeclError(const char *name);

        bool in_loop = false;

    private:
        // keep the order by simply using vector
        std::vector<SymbolEntry> entries;
        std::vector<const char *> decl_error;
        uint8_t level;

        
};

#endif