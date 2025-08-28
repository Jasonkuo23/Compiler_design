#include "sema/SymbolManager.hpp"

SymbolEntry *SymbolManager::lookup(char *name) {
    if (tables.empty()) {
        return nullptr;
    }
    for (size_t i = tables.size() - 1; i < tables.size(); --i) {
        SymbolEntry *entry = tables[i]->lookup(name);
        if (entry != nullptr) {
            return entry;
        }
    }
}

SymbolEntry *SymbolManager::tlookup(char *name) {
    if (tables.empty()) {
        return nullptr;
    }
    for (auto t : tables) {
        SymbolEntry *entry = t->lookup(name);
        if (entry != nullptr) {
            return entry;
        }
    }
    return nullptr;
}

void SymbolManager::pushLoop(char *loop) {
    loops.push_back(loop);
}

int SymbolManager::checkLoop(const char *loop) {
    for (const auto &l : loops) {
        if (l == loop) {
            return 1;
        }
    }
    return 0;
}

int SymbolManager::checkLoopVar(const char *loop_var) {
    for (const auto &lv : loops_var) {
        if (std::string(loop_var) == std::string(lv)) {
            return 1;
        }
    }
    return 0;
}

void SymbolManager::pushScope(SymbolTable *new_scope) {
    tables.push_back(new_scope);
}

void SymbolManager::popScope() {
    if (!tables.empty()) {
        tables.pop_back();
    }
}