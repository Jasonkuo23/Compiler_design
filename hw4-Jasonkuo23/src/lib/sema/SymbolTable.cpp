#include "sema/SymbolTable.hpp"

#include <iostream>

void SymbolTable::addSymbol(SymbolEntry &entry) {
    entries.push_back(entry);
}

void SymbolTable::dumpSymbol(void) {
    dumpDemarcation('=');
    printf("%-33s%-11s%-11s%-17s%-11s\n", "Name", "Kind", "Level", "Type",
                                            "Attribute");
    dumpDemarcation('-');
    for (auto &en : entries) {
        en.dump();
    }
    dumpDemarcation('-');
}

SymbolEntry *SymbolTable::lookup(char *name) {
    for (auto &en : entries) {
        if (en.getVariableName() == name) {
            return &en;
        }
    }
    return nullptr;
}

void SymbolTable::dumpDemarcation(const char chr) {
    for (size_t i = 0; i < 110; ++i) {
        printf("%c", chr);
    }
    puts("");
}

int SymbolTable::checkRedeclaration(const char *name) {
    if (!entries.empty()) {
        for (auto &en : entries) {
            if (en.getVariableName() == name) {
                return 1;
            }
        }
    }
    return 0;
}

bool SymbolTable::checkDeclError(const char *name) {
    if (!decl_error.empty()) {
        for (auto &en : decl_error) {
            if (*en == *name) {
                return true;
            }
        }
    }
    return false;
}