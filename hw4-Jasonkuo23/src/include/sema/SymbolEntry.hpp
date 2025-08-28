#ifndef SEMANTIC_SYMBOL_ENTRY_HPP
#define SEMANTIC_SYMBOL_ENTRY_HPP

#include "AST/PType.hpp"
#include "AST/function.hpp"

#include <vector>
#include <string>

class SymbolEntry {
    public:
        enum class Kinds : uint8_t {
            kProgram,
            kFunction,
            kParameter,
            kVariable,
            kLoop_var,
            kConstant,
        };
        SymbolEntry(const char *p_variableName, Kinds p_kind, int p_level, PTypeSharedPtr p_type, const char *p_attribute)
            : VariableName(p_variableName), kind(p_kind), level(p_level), type(p_type), attribute(p_attribute) {}

        const std::string getVariableName() const { return VariableName; }
        const Kinds getKind() const { return kind; }
        const int getLevel() const { return level; }
        const PTypeSharedPtr getType() const { return type; }
        const std::string getAttribute() const { return attribute; }
        FunctionNode *getFunction() const { return func; }

        void setKind(Kinds p_kind) { kind = p_kind; }
        void setAttribute(const char *p_attribute) { attribute = p_attribute; }
        void setFunction(FunctionNode *p_func) { func = p_func; }

        void dump() const;

    private:
        const char * VariableName;
        Kinds kind;
        int level;
        PTypeSharedPtr type;
        const char *attribute;
        FunctionNode *func = nullptr;
};

#endif