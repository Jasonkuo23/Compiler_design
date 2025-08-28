#include "sema/Error.hpp"
#include "sema/SemanticAnalyzer.hpp"
#include "visitor/AstNodeInclude.hpp"

#include <string>

void SemanticAnalyzer::visit(ProgramNode &p_program) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */

    s_manager = new SymbolManager();
    SymbolTable *new_table = new SymbolTable();
    PTypeSharedPtr t = std::make_shared<PType>(PType::PrimitiveTypeEnum::kVoidType);
    SymbolEntry *new_entry = new SymbolEntry(p_program.getNameCString(), SymbolEntry::Kinds::kProgram, 0, t, ""); 
   
    new_table->addSymbol(*new_entry);
    s_manager->pushScope(new_table);
    prev_kind = SymbolEntry::Kinds::kProgram;
    add_table = true;
    func.push_back(new_entry);
    p_program.visitChildNodes(*this);
    func.pop_back();
    if(opt_dump) {
        new_table->dumpSymbol();
    }
    s_manager->popScope();
}

void SemanticAnalyzer::visit(DeclNode &p_decl) {
    p_decl.visitChildNodes(*this);
}

void SemanticAnalyzer::visit(VariableNode &p_variable) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_variable.visitChildNodes(*this);
    SymbolTable *s_table = s_manager->getCurrentTable();
    int in = (s_table->checkRedeclaration(p_variable.getNameCString()) ||
                s_manager->checkLoopVar(p_variable.getNameCString()));
    if (in) {
        SymbolRedeclarationError error(p_variable.getLocation(), p_variable.getNameCString());
        m_error_printer.print(error);
        errors = true;
        in_loop = false;
        return;
    }

    PTypeSharedPtr type = p_variable.getType();
    if (type->get_dimensions() > 0) {
        for(auto dim : type->getDVector()) {
            if (dim <= 0) {
                NonPositiveArrayDimensionError error(p_variable.getLocation(), p_variable.getNameCString());
                m_error_printer.print(error);
                errors = true;
                s_table->pushDeclError(p_variable.getNameCString());
                break;
            }
        }
    }
    
    SymbolEntry::Kinds k;
    uint8_t level = s_table->getLevel();
    switch (prev_kind) {
        case SymbolEntry::Kinds::kProgram:
            k = SymbolEntry::Kinds::kVariable;
            break;
        case SymbolEntry::Kinds::kFunction:
            k = SymbolEntry::Kinds::kParameter;
            attr = "";
            break;
        case SymbolEntry::Kinds::kVariable:
            k = SymbolEntry::Kinds::kVariable;
            attr = "";
            break;
        case SymbolEntry::Kinds::kLoop_var:
            k = SymbolEntry::Kinds::kLoop_var;
            s_manager->pushLoopVar(p_variable.getNameCString());
            prev_kind = SymbolEntry::Kinds::kVariable;
            attr = "";
            break;
        case SymbolEntry::Kinds::kConstant:
            k = SymbolEntry::Kinds::kConstant;
            prev_kind = SymbolEntry::Kinds::kVariable;
            break;
        default:
            break;
    }

    SymbolEntry *new_entry = new SymbolEntry(p_variable.getNameCString(), k, level, type, attr);
    s_table->addSymbol(*new_entry);
    attr = "";
}

void SemanticAnalyzer::visit(ConstantValueNode &p_constant_value) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    
    prev_kind = SymbolEntry::Kinds::kConstant;
    attr = p_constant_value.getConstantValueCString();
    PTypeSharedPtr type = std::make_shared<PType>(p_constant_value.getTypeSharedPtr()->getPrimitiveType());
    p_constant_value.setType(type);
}

void SemanticAnalyzer::visit(FunctionNode &p_function) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    
    SymbolTable *s_table = s_manager->getCurrentTable();
    SymbolEntry *new_entry;
    if (s_table != nullptr) {
        int in = (s_table->checkRedeclaration(p_function.getNameCString()) ||
                  s_manager->checkLoop(p_function.getNameCString()));
        if (in) {
            SymbolRedeclarationError error(p_function.getLocation(), p_function.getNameCString());
            m_error_printer.print(error);
            errors = true;
            in_loop = false;
        }
        else {
            const PType *type = p_function.getRetType();
            new_entry = new SymbolEntry(p_function.getNameCString(), SymbolEntry::Kinds::kFunction, s_manager->getCurrentLevel(), std::make_shared<PType>(type->getPrimitiveType()), p_function.getFuncAttr());
            new_entry->setFunction(&p_function);
            s_table->addSymbol(*new_entry);
        }
    }

    SymbolTable *new_table = new SymbolTable(s_table->getLevel() + 1);
    s_manager->pushScope(new_table);
    prev_kind = SymbolEntry::Kinds::kFunction;
    add_table = false;
    func.push_back(new_entry);
    p_function.visitChildNodes(*this);
    func.pop_back();
    if(opt_dump) {
        new_table->dumpSymbol();
    }
    s_manager->popScope();
}

void SemanticAnalyzer::visit(CompoundStatementNode &p_compound_statement) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */

    SymbolTable *s_table;
    bool pop_table = false;
    if (add_table) {
        uint8_t level = s_manager->getCurrentTable()->getLevel() + 1;
        s_table = new SymbolTable(s_manager->getCurrentTable()->getLevel() + 1);
        s_manager->pushScope(s_table);
        pop_table = true;
    }
    else {
        s_table = s_manager->getCurrentTable();
        add_table = true;
    }

    if(prev_kind == SymbolEntry::Kinds::kFunction) prev_kind = SymbolEntry::Kinds::kVariable;

    p_compound_statement.visitChildNodes(*this);

    if(opt_dump && pop_table) {
        s_table->dumpSymbol();
    }

    if(pop_table) s_manager->popScope();
}

void SemanticAnalyzer::visit(PrintNode &p_print) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    
    p_print.visitChildNodes(*this);

    ExpressionNode *target = p_print.getTarget();
    if (target == nullptr) return;
    if (target->getType() == nullptr) return;
    if (target->getType()->isVoid()) {
        PrintOutNonScalarTypeError error(p_print.getTarget()->getLocation());
        m_error_printer.print(error);
        errors = true;
        return;
    }

    if (check_scalar) {
        PrintOutNonScalarTypeError error(p_print.getTarget()->getLocation());
        m_error_printer.print(error);
        errors = true;
    }
}

void SemanticAnalyzer::visit(BinaryOperatorNode &p_bin_op) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_bin_op.visitChildNodes(*this);

    PType *l_type = p_bin_op.getlType();
    PType *r_type = p_bin_op.getrType();
    if (l_type == nullptr || r_type == nullptr) return;

    Operator op = p_bin_op.getOp();
    if ((l_type->isReal() || l_type->isInteger()) && (r_type->isReal() || r_type->isInteger())) {
        PType *tl = p_bin_op.getlType();
        PType *tr = p_bin_op.getrType();
        if (l_type->get_dimensions() > 0) {
            tl = p_bin_op.getlArrayType();
        }
        if (r_type->get_dimensions() > 0) {
            tr = p_bin_op.getrArrayType();
        }
        if ((tl->get_dimensions() != 0) || (tr->get_dimensions() != 0)) {
            InvalidBinaryOperandError error(p_bin_op.getLocation(), op, tl, tr);
            m_error_printer.print(error);
            errors = true;
            check_scalar = false;
            return;
        }
    }
    if (!(check_scalar || check_right)) {    
        if (op == Operator::kPlusOp || op == Operator::kMinusOp ||
            op == Operator::kMultiplyOp || op == Operator::kDivideOp) {
            if ((l_type->isReal() || l_type->isInteger()) && (r_type->isReal() || r_type->isInteger())) {
                PType::PrimitiveTypeEnum type = l_type->isReal() || r_type->isReal() ? PType::PrimitiveTypeEnum::kRealType : PType::PrimitiveTypeEnum::kIntegerType;
                p_bin_op.setType(std::make_shared<PType>(type));
                return;
            }
        }
        else if (op == Operator::kModOp) {
            if (l_type->isInteger() && r_type->isInteger()) {
                p_bin_op.setType(std::make_shared<PType>(PType::PrimitiveTypeEnum::kIntegerType));
                return;
            }
        }
        else if (op == Operator::kAndOp || op == Operator::kOrOp) {
            if (l_type->isBool() && r_type->isBool()) {
                p_bin_op.setType(std::make_shared<PType>(PType::PrimitiveTypeEnum::kBoolType));
                return;
            }
        }
        else if (op == Operator::kLessOp || op == Operator::kLessOrEqualOp ||
                op == Operator::kGreaterOp || op == Operator::kGreaterOrEqualOp ||
                op == Operator::kEqualOp || op == Operator::kNotEqualOp) {
            if ((l_type->isReal() || l_type->isInteger()) && (r_type->isReal() || r_type->isInteger())) {
                p_bin_op.setType(std::make_shared<PType>(PType::PrimitiveTypeEnum::kBoolType));
                return;
            }
        }

        if (op == Operator::kPlusOp) {
            if (l_type->isString() && r_type->isString()) {
                p_bin_op.setType(std::make_shared<PType>(PType::PrimitiveTypeEnum::kStringType));
                return;
            }
        }
    }

    if (l_type->get_dimensions() > 0) {
        l_type = p_bin_op.getlArrayType();
    }
    if (r_type->get_dimensions() > 0) {
        r_type = p_bin_op.getrArrayType();
    }
    InvalidBinaryOperandError error(p_bin_op.getLocation(), op, l_type, r_type);
    m_error_printer.print(error);
    errors = true;
    check_scalar = false;
}

void SemanticAnalyzer::visit(UnaryOperatorNode &p_un_op) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_un_op.visitChildNodes(*this);

    PType *type = p_un_op.getType();
    Operator op = p_un_op.getOp();
    if (type == nullptr) return;

    if (op == Operator::kNotOp) {
        if (type->getPrimitiveType() != PType::PrimitiveTypeEnum::kBoolType || check_scalar) {
            InvalidUnaryOperandError error(p_un_op.getLocation(), op, type);
            m_error_printer.print(error);
            errors = true;
            check_scalar = false;
            return;
        }
    }

    if (op == Operator::kNegOp) {
        if (type->getPrimitiveType() != PType::PrimitiveTypeEnum::kIntegerType && type->getPrimitiveType() != PType::PrimitiveTypeEnum::kRealType) {
            InvalidUnaryOperandError error(p_un_op.getLocation(), op, type);
            m_error_printer.print(error);
            errors = true;
            return;
        }
    }
}

void SemanticAnalyzer::visit(FunctionInvocationNode &p_func_invocation) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_func_invocation.visitChildNodes(*this);
    SymbolEntry *s_entry = s_manager->lookup(const_cast<char *>(p_func_invocation.getNameCString()));
    if (s_entry == nullptr) {
        UndeclaredSymbolError error(p_func_invocation.getLocation(), p_func_invocation.getNameCString());
        m_error_printer.print(error);
        errors = true;
        return;
    }
    if (s_entry->getKind() != SymbolEntry::Kinds::kFunction) {
        NonFunctionSymbolError error(p_func_invocation.getLocation(), p_func_invocation.getNameCString());
        m_error_printer.print(error);
        errors = true;
        return;
    }
    const auto &args = p_func_invocation.getArguments();
    FunctionNode *func = s_entry->getFunction();
    auto *paras = func->getParameters();
    
    if (paras == nullptr) {
        if (args.size() != 0) {
            ArgumentNumberMismatchError error(p_func_invocation.getLocation(), p_func_invocation.getNameCString());
            m_error_printer.print(error);
            errors = true;
            return;
        }
        return;
    }
    if (args.size() != paras->size()) {
        ArgumentNumberMismatchError error(p_func_invocation.getLocation(), p_func_invocation.getNameCString());
        m_error_printer.print(error);
        errors = true;
        return;
    }

    for (size_t i = 0; i < args.size(); i++) {
        const PType *expected = (*paras)[i]->getVariables()[0]->getType().get();
        const PType *actual = args[i]->getType().get();
        if (expected == nullptr || actual == nullptr) return;
        
        if ((std::string(expected->getPTypeCString()) == "real") && (std::string(actual->getPTypeCString()) == "integer")) continue;
        if (expected->getPrimitiveType() != actual->getPrimitiveType()) {
            IncompatibleArgumentTypeError error(args[i].get()->getLocation(), expected, actual);
            m_error_printer.print(error);
            errors = true;
            return;
        }
    }
    p_func_invocation.setType(std::make_shared<PType>(func->getRetType()->getPrimitiveType()));

}

void SemanticAnalyzer::visit(VariableReferenceNode &p_variable_ref) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */

    p_variable_ref.visitChildNodes(*this);
    
    SymbolEntry *s_entry = s_manager->lookup(const_cast<char *>(p_variable_ref.getNameCString()));
    if (s_entry == nullptr) {
        UndeclaredSymbolError error(p_variable_ref.getLocation(), p_variable_ref.getNameCString());
        m_error_printer.print(error);
        errors = true;
        if (check_scalar) check_right = true;
        check_scalar = false;
        return;
    }

    SymbolEntry::Kinds k = s_entry->getKind();
    if (k != SymbolEntry::Kinds::kParameter &&
        k != SymbolEntry::Kinds::kVariable &&
        k != SymbolEntry::Kinds::kLoop_var &&
        k != SymbolEntry::Kinds::kConstant) {
        NonVariableSymbolError error(p_variable_ref.getLocation(), p_variable_ref.getNameCString());
        m_error_printer.print(error);
        errors = true;
        if (check_scalar) check_right = true;
        check_scalar = false;
        return;
    }

    if (s_manager->getCurrentTable()->checkDeclError(p_variable_ref.getNameCString())) return;

    for (auto &indices : p_variable_ref.getIndices()) {
        if (indices == nullptr) return;
        PType *type = indices->getType().get();
        if (!type) return;
        if (type->getPrimitiveType() != PType::PrimitiveTypeEnum::kIntegerType) {
            NonIntegerArrayIndexError error(indices.get()->getLocation());
            m_error_printer.print(error);
            errors = true;
            check_scalar = false;
            if (check_scalar) check_right = true;
            return;
        }
    }
    uint8_t rs = s_entry->getType()->get_dimensions();
    uint8_t s = p_variable_ref.getDimensions();
    if (rs < s) {
        OverArraySubscriptError error(p_variable_ref.getLocation(), p_variable_ref.getNameCString());
        m_error_printer.print(error);
        errors = true;
        check_scalar = false;
        if (check_scalar) check_right = true;
        return;
    }
    
    PType *type = new PType(s_entry->getType()->getPrimitiveType());
    PType *arr_type = new PType(s_entry->getType()->getPrimitiveType());
    if (rs > 0) {
        std::vector<uint64_t> dims = s_entry->getType()->getDVector();
        std::vector<uint64_t> arr_dims = s_entry->getType()->getDVector();
        type->setDimensions(dims);
        arr_dims.erase(arr_dims.begin(), arr_dims.begin() + s);
        arr_type->setDimensions(arr_dims);
    }
    p_variable_ref.setType(std::make_shared<PType>(*type));
    p_variable_ref.setArrayType(std::make_shared<PType>(*arr_type));

    if (rs != s) {
        check_scalar = true;
    }
    else {
        check_scalar = false;
        if (check_scalar) check_right = true;
    }
}

void SemanticAnalyzer::visit(AssignmentNode &p_assignment) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    check_right = false;
    p_assignment.visitChildNodes(*this);

    VariableReferenceNode *l_value = p_assignment.getLValue();
    ExpressionNode *expr = p_assignment.getExpr();
    SymbolEntry *s_entry = s_manager->lookup(const_cast<char *>(l_value->getNameCString()));
    if (s_entry == nullptr) return;

    if (check_scalar && l_value->getType()->isArray()) {
        AssignWithArrayTypeError error(l_value->getLocation());
        m_error_printer.print(error);
        errors = true;
        return;
    }
    if (s_entry->getKind() == SymbolEntry::Kinds::kConstant) {
        AssignToConstantError error(l_value->getLocation(), l_value->getNameCString());
        m_error_printer.print(error);
        errors = true;
        return;
    }
    s_entry = s_manager->tlookup(const_cast<char *>(l_value->getNameCString()));
    if (in_loop && s_entry->getKind() == SymbolEntry::Kinds::kLoop_var) {
        AssignToLoopVarError error(l_value->getLocation());
        m_error_printer.print(error);
        errors = true;
        return;
    }

    if (expr == nullptr) return;
    if (expr->getType() == nullptr) return;
    if (check_scalar && expr->getType()->isArray()) {
        AssignWithArrayTypeError error(expr->getLocation());
        m_error_printer.print(error);
        errors = true;
        return;
    }

    PType *l_type = l_value->getType().get();
    PType *ex_type = expr->getType().get();

    if (check_scalar || check_right) {
       l_type = l_value->getArrayType().get();
        IncompatibleAssignmentError error(p_assignment.getLocation(), l_type, ex_type);
        m_error_printer.print(error);
        errors = true;
        return; 
    }
    if (l_type->isReal() && ex_type->isInteger()) return;
    if (l_type->getPrimitiveType() != ex_type->getPrimitiveType()) {
        l_type = l_value->getArrayType().get();
        IncompatibleAssignmentError error(p_assignment.getLocation(), l_type, ex_type);
        m_error_printer.print(error);
        errors = true;
        return;
    }
}

void SemanticAnalyzer::visit(ReadNode &p_read) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_read.visitChildNodes(*this);

    if (check_scalar) {
        ReadToNonScalarTypeError error(p_read.getTarget()->getLocation());
        m_error_printer.print(error);
        errors = true;
        return;
    }

    const char *name = p_read.getTarget()->getNameCString();
    SymbolEntry *s_entry = s_manager->lookup(const_cast<char *>(name));
    if (s_entry == nullptr) {
        return;
    }
    
    if (s_entry->getKind() == SymbolEntry::Kinds::kConstant || s_entry->getKind() == SymbolEntry::Kinds::kLoop_var) {
        ReadToConstantOrLoopVarError error(p_read.getTarget()->getLocation());
        m_error_printer.print(error);
        errors = true;
    }
}

void SemanticAnalyzer::visit(IfNode &p_if) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_if.visitChildNodes(*this);

    ExpressionNode *expr = p_if.getCondition();
    if (expr->getType() == nullptr || expr->getType()->isBool()) return;
    NonBooleanConditionError error(expr->getLocation());
    m_error_printer.print(error);
    errors = true; 
}

void SemanticAnalyzer::visit(WhileNode &p_while) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_while.visitChildNodes(*this);
}

void SemanticAnalyzer::visit(ForNode &p_for) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    SymbolTable *new_table = new SymbolTable(s_manager->getCurrentTable()->getLevel() + 1);
    s_manager->pushScope(new_table);
    prev_kind = SymbolEntry::Kinds::kLoop_var;
    add_table = true;
    p_for.visitChildNodes(*this);
    in_loop = true;
    p_for.visitBody(*this);
    in_loop = false;

    if (opt_dump) {
        new_table->dumpSymbol();
    }
    s_manager->popScope();
    s_manager->popLoopVar();

    ExpressionNode *init = p_for.getInitStmt()->getExpr();
    uint64_t init_value = static_cast<ConstantValueNode *>(init)->getConstant()->getValue().integer;
    ExpressionNode *end = p_for.getEndCondition();
    uint64_t end_value = static_cast<ConstantValueNode *>(end)->getConstant()->getValue().integer;

    if (init_value > end_value) {
        NonIncrementalLoopVariableError error(p_for.getLocation());
        m_error_printer.print(error);
        errors = true;
    }
}

void SemanticAnalyzer::visit(ReturnNode &p_return) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    SymbolEntry::Kinds k = prev_kind;
    p_return.visitChildNodes(*this);
    prev_kind = k;
    
    SymbolEntry *s_symbol = func.back();
    if (!s_symbol) return;
    PType *ret_val_type = p_return.getRetVal() ? p_return.getRetVal()->getType().get() : nullptr;
    
    if (s_symbol->getKind() == SymbolEntry::Kinds::kProgram) {
        if (ret_val_type != nullptr) {
            ReturnFromVoidError error(p_return.getLocation());
            m_error_printer.print(error);
            errors = true;
            return;
        }
    }
    FunctionNode *func = s_symbol->getFunction();
    if(!func) return;
    PType *ret_type = func->getRetType();
    if (ret_type->isVoid()) {
        if (ret_val_type != nullptr) {
            ReturnFromVoidError error(p_return.getLocation());
            m_error_printer.print(error);
            errors = true;
            return;
        }
    }

    if (ret_val_type == nullptr) return;
    if (ret_type->getPrimitiveType() == PType::PrimitiveTypeEnum::kRealType && ret_val_type->getPrimitiveType() == PType::PrimitiveTypeEnum::kIntegerType) {
        return;
    }
    if ((ret_type->getPrimitiveType() != ret_val_type->getPrimitiveType())) {
        IncompatibleReturnTypeError error(p_return.getRetVal()->getLocation(), ret_type, ret_val_type);
        m_error_printer.print(error);
        errors = true;
        return;
    }
    if (check_scalar) {
        ret_val_type = p_return.getRetVal()->getArrayType().get();
        IncompatibleReturnTypeError error(p_return.getRetVal()->getLocation(), ret_type, ret_val_type);
        m_error_printer.print(error);
        errors = true;
        return;
    }

}
