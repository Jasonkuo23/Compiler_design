#include "sema/SymbolEntry.hpp"

#include <iostream>

void SymbolEntry::dump() const {
    printf("%-33s", VariableName);
    std::string ki;
    switch (kind) {
        case Kinds::kProgram:
            ki = "program";
            break;
        case Kinds::kFunction:
            ki = "function";
            break;
        case Kinds::kParameter:
            ki = "parameter";
            break;
        case Kinds::kVariable:
            ki = "variable";
            break;
        case Kinds::kLoop_var:
            ki = "loop_var";
            break;
        case Kinds::kConstant:
            ki = "constant";
            break;
    }
    printf("%-11s", ki.c_str());
    if (level == 0) {
        printf("%d%-10s",0,"(global)");
    } 
    else {
        printf("%d%-10s", level, "(local)");
    }
    printf("%-17s", type->getPTypeCString());
    printf("%-11s", attribute);
    puts("");
}