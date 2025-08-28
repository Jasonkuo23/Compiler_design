#include "AST/CompoundStatement.hpp"
#include "AST/for.hpp"
#include "AST/function.hpp"
#include "AST/program.hpp"
#include "codegen/CodeGenerator.hpp"
#include "sema/SemanticAnalyzer.hpp"
#include "sema/SymbolTable.hpp"
#include "visitor/AstNodeInclude.hpp"

#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <map>
#include <string>

static const char *reg[] = {"a0", "a1", "a2", "a3", "a4", "a5",
                    "a6", "a7", "t3", "t4", "t5", "t6"};

static std::map<std::string, int> offset;

void pushOffset(std::string name, int value) {
    if (offset.find(name) == offset.end()) {
        offset[name] = value;
    }
    else {
        offset[name] += value;
    }
}
CodeGenerator::CodeGenerator(const std::string &source_file_name,
                             const std::string &save_path,
                             std::unordered_map<SemanticAnalyzer::AstNodeAddr,
                                                      SymbolManager::Table>
                                 &&p_symbol_table_of_scoping_nodes)
    : m_symbol_manager(false /* no dump */),
      m_source_file_path(source_file_name),
      m_symbol_table_of_scoping_nodes(std::move(p_symbol_table_of_scoping_nodes)) {
    // FIXME: assume that the source file is always xxxx.p
    const auto &real_path =
        save_path.empty() ? std::string{"."} : save_path;
    auto slash_pos = source_file_name.rfind('/');
    auto dot_pos = source_file_name.rfind('.');

    if (slash_pos != std::string::npos) {
        ++slash_pos;
    } else {
        slash_pos = 0;
    }
    auto output_file_path{
        real_path + "/" +
        source_file_name.substr(slash_pos, dot_pos - slash_pos) + ".S"};
    m_output_file.reset(fopen(output_file_path.c_str(), "w"));
    assert(m_output_file.get() && "Failed to open output file");
}

static void dumpInstructions(FILE *p_out_file, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(p_out_file, format, args);
    va_end(args);
}

void pushstack(FILE *p_out_file) {
    constexpr const char *const riscv_push_stack =
        "    addi  sp, sp, -128\n"
        "    sw  ra, 124(sp)\n"
        "    sw  s0, 120(sp)\n"
        "    addi  s0, sp, 128\n";
    dumpInstructions(p_out_file, riscv_push_stack);
}

void popstack(FILE *p_out_file) {
    constexpr const char *const riscv_pop_stack =
        "    lw  ra, 124(sp)\n"
        "    lw  s0, 120(sp)\n"
        "    addi  sp, sp, 128\n"
        "    jr ra\n";
    dumpInstructions(p_out_file, riscv_pop_stack);
}

void CodeGenerator::visit(ProgramNode &p_program) {
    // Generate RISC-V instructions for program header
    // clang-format off
    constexpr const char *const riscv_assembly_file_prologue =
        "    .file \"%s\"\n"
        "    .option nopic\n";
    // clang-format on
    dumpInstructions(m_output_file.get(), riscv_assembly_file_prologue,
                     m_source_file_path.c_str());

    // Reconstruct the scope for looking up the symbol entry.
    // Hint: Use m_symbol_manager->lookup(symbol_name) to get the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_program)));
    
    auto visit_ast_node = [&](auto &ast_node) { ast_node->accept(*this); };
    for_each(p_program.getDeclNodes().begin(), p_program.getDeclNodes().end(),
             visit_ast_node);
    for_each(p_program.getFuncNodes().begin(), p_program.getFuncNodes().end(),
             visit_ast_node);

    constexpr const char *const riscv_assembly_file_epilogue = 
        ".section    .text\n"
        "    .align 2\n"
        "    .globl main\n"
        "    .type main, @function\n"
        "main:\n";    
    dumpInstructions(m_output_file.get(), riscv_assembly_file_epilogue);
    pushstack(m_output_file.get());
    offset = -12;
    sp += -128;
    fp = sp + 128;

    m_symbol_manager.pushScope();
    const_cast<CompoundStatementNode &>(p_program.getBody()).accept(*this);
    m_symbol_manager.popScope();
    
    popstack(m_output_file.get());
    offset = -12;
    sp += 128;
    fp = sp + 128;

    dumpInstructions(m_output_file.get(), "    .size main, .-main\n");

    m_symbol_manager.popScope();
}

void CodeGenerator::visit(DeclNode &p_decl) {
    p_decl.visitChildNodes(*this);
}

void CodeGenerator::visit(VariableNode &p_variable) {
    //printf("visit variable %s\n", p_variable.getNameCString());
    const char *name = p_variable.getNameCString();
    SymbolEntry *entry = const_cast<SymbolEntry *>(m_symbol_manager.lookup(name));
    if (entry->getLevel() == 0) {
        if (p_variable.getConstantPtr()) {
            dumpInstructions(m_output_file.get(),
                                ".section    .rodata\n"
                                "    .align 2\n"
                                "    .globl %s\n"
                                "    .type %s, @object\n"
                                "%s:\n"
                                "    .word %s\n",
                                name, name, name,
                                p_variable.getConstantPtr()->getConstantValueCString());
        }
        else {
            dumpInstructions(m_output_file.get(), ".comm %s, %d, %d\n", name, 4, 4);
        }
        return;
    }
    if (entry->getKind() == SymbolEntry::KindEnum::kParameterKind) {
        entry->setPosition(fp + offset);
        printf("set position %d for parameter %s\n", 
               entry->getPosition(), entry->getNameCString());
        dumpInstructions(m_output_file.get(), 
                         "    sw  %s, %d(s0)\n",
                         reg[(-offset - 12) / 4], offset);
        offset -= 4;
        return;
    }
    if (entry->getLevel() > 0){
        entry->setPosition(fp + offset);
        printf("set position %d for variable %s\n", 
               entry->getPosition(), entry->getNameCString());

        if (entry->getKind() == SymbolEntry::KindEnum::kVariableKind || 
            entry->getKind() == SymbolEntry::KindEnum::kLoopVarKind) {
            dumpInstructions(m_output_file.get(),
                         "    addi  t0, s0, %d      # variable n\n"
                         "    addi  sp, sp, -4\n"
                         "    sw  t0, 0(sp)\n"
                         "    addi  sp, sp, -4\n"
                         "    sw  t0, 0(sp)\n"
                         "    lw  t0, 0(sp)\n"
                         "    addi  sp, sp, 4\n"
                         "    lw  t1, 0(sp)\n"
                         "    addi  sp, sp, 4\n"
                         "    sw  t0, 0(t1)\n",
                         offset);
        }
        else if (entry->getKind() == SymbolEntry::KindEnum::kConstantKind) {
            dumpInstructions(m_output_file.get(),
                            "    addi  t0, s0, %d      # constant n\n"
                            "    addi  sp, sp, -4\n"
                            "    sw  t0, 0(sp)\n",
                            offset);

            p_variable.visitChildNodes(*this);
            dumpInstructions(m_output_file.get(),
                             "    lw  t0, 0(sp)\n"
                             "    addi  sp, sp, 4\n"
                             "    lw  t1, 0(sp)\n"
                             "    addi  sp, sp, 4\n"
                             "    sw  t0, 0(t1)\n");
        }
        offset -= 4;
        return;
    }
}

void CodeGenerator::visit(ConstantValueNode &p_constant_value) {
    const char *value = p_constant_value.getConstantValueCString();
    if (p_constant_value.getTypePtr()->isBool()) {
        value = (p_constant_value.getTypePtr()->isBool()) ? "1" : "0";
    }
    dumpInstructions(m_output_file.get(),
                     "    li t0, %s\n"
                     "    addi sp, sp, -4\n"
                     "    sw t0, 0(sp)\n",
                     value);
    sp += -4;
}

void CodeGenerator::visit(FunctionNode &p_function) {
    // Reconstruct the scope for looking up the symbol entry.
    //printf("visit function %s\n", p_function.getNameCString());
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_function)));
    
    char *name = const_cast<char *>(p_function.getNameCString());
    dumpInstructions(m_output_file.get(),
                     ".section    .text\n"
                     "    .align 2\n"
                     "    .globl %s\n"
                     "    .type %s, @function\n"
                     "%s:\n",
                     name, name, name);
    pushstack(m_output_file.get());
    offset = -12;
    sp += -128;
    fp = sp + 128;

    p_function.visitChildNodes(*this);

    popstack(m_output_file.get());
    offset = -12;
    sp += 128;
    fp = sp + 128;
    dumpInstructions(m_output_file.get(),
                     "    .size %s, .-%s\n",
                     name, name);

    // Remove the entries in the hash table
    m_symbol_manager.popScope();
}

void CodeGenerator::visit(CompoundStatementNode &p_compound_statement) {
    // Reconstruct the scope for looking up the symbol entry.
    auto  it = m_symbol_table_of_scoping_nodes.find(&p_compound_statement);
    if (it == m_symbol_table_of_scoping_nodes.end()) {
        m_symbol_manager.pushScope();
    }
    else {
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_compound_statement)));
    }
    for (const auto &decl : p_compound_statement.getDeclNodes()) {
        decl->accept(*this);
    }
    for (const auto &statement : p_compound_statement.getStatementNodes()) {
        statement->accept(*this);
    }

    m_symbol_manager.popScope();
}

void CodeGenerator::visit(PrintNode &p_print) {
    p_print.visitChildNodes(*this);

    dumpInstructions(m_output_file.get(),
                     "    lw a0, 0(sp)\n"
                     "    addi sp, sp, 4\n"
                     "    jal ra, printInt\n");
    sp += -4;
}

void CodeGenerator::visit(BinaryOperatorNode &p_bin_op) {
    //printf("visit binary op %s\n", p_bin_op.getOpCString());
    p_bin_op.visitChildNodes(*this);

    dumpInstructions(m_output_file.get(),
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    lw  t1, 0(sp)\n"
                     "    addi sp, sp, 4\n");

    switch (p_bin_op.getOp()) {
        case Operator::kPlusOp:
            dumpInstructions(m_output_file.get(), "    add t0, t1, t0\n");
            break;
        case Operator::kMinusOp:
            dumpInstructions(m_output_file.get(), "    sub t0, t1, t0\n");
            break;
        case Operator::kMultiplyOp:
            dumpInstructions(m_output_file.get(), "    mul t0, t1, t0\n");
            break;
        case Operator::kDivideOp:
            dumpInstructions(m_output_file.get(), "    div t0, t1, t0\n");
            break;
        case Operator::kModOp:
            dumpInstructions(m_output_file.get(), "    rem t0, t1, t0\n");
            break;
        case Operator::kLessOp:
            dumpInstructions(m_output_file.get(), "    slt t0, t1, t0\n");
            break;
        case Operator::kLessOrEqualOp:
            dumpInstructions(m_output_file.get(),
                             "    slt t0, t0, t1\n"
                             "    seqz t0, t0\n");
            break;
        case Operator::kGreaterOp:
            dumpInstructions(m_output_file.get(), "    slt t0, t0, t1\n");
            break;
        case Operator::kGreaterOrEqualOp:
            dumpInstructions(m_output_file.get(),
                             "    slt t0, t1, t0\n"
                             "    seqz t0, t0\n");
            break;
        case Operator::kEqualOp:
            dumpInstructions(m_output_file.get(),
                             "    sub t0, t1, t0\n"
                             "    seqz t0, t0\n");
            break;
        case Operator::kNotEqualOp:
            dumpInstructions(m_output_file.get(),
                             "    sub t0, t1, t0\n"
                             "    snez t0, t0\n");
            break;
    }

    dumpInstructions(m_output_file.get(),
                     "    addi sp, sp, -4\n"
                     "    sw t0, 0(sp)\n");
    sp += -4;
}

void CodeGenerator::visit(UnaryOperatorNode &p_un_op) {
    p_un_op.visitChildNodes(*this);

    switch(p_un_op.getOp()) {
        case Operator::kNegOp: {
            dumpInstructions(m_output_file.get(),
                             "    lw  t0, 0(sp)\n"
                             "    addi  sp, sp, 4\n"
                             "    neg  t0, t0\n"
                             "    addi  sp, sp, -4\n"
                             "    sw  t0, 0(sp)\n");
            break;
        }
        case Operator::kNotOp: {
            dumpInstructions(m_output_file.get(),
                             "    lw  t0, 0(sp)\n"
                             "    addi  sp, sp, 4\n"
                             "    seqz  t0, t0\n"
                             "    addi  sp, sp, -4\n"
                             "    sw  t0, 0(sp)\n");
            break;
        }
    }
}

void CodeGenerator::visit(FunctionInvocationNode &p_func_invocation) {
    p_func_invocation.visitChildNodes(*this);
    for (int i = p_func_invocation.getArguments().size() - 1; i >= 0; --i) {
        dumpInstructions(m_output_file.get(),
                         "    lw  %s, 0(sp)\n"
                         "    addi  sp, sp, 4\n",
                         reg[i]);
        sp += 4;
    }
    dumpInstructions(m_output_file.get(),
                     "    jal ra, %s\n"
                     "    mv  t0, a0\n"
                     "    addi  sp, sp, -4\n"
                     "    sw  t0, 0(sp)\n",
                     p_func_invocation.getNameCString());
    sp += -4;
}

void CodeGenerator::visit(VariableReferenceNode &p_variable_ref) {
    //printf("visit variable ref %s\n", p_variable_ref.getNameCString());
    const char *var_name = p_variable_ref.getNameCString();
    const SymbolEntry *entry = m_symbol_manager.lookup(var_name);
    if (left) {
        if (entry->getLevel() == 0) {
            dumpInstructions(m_output_file.get(),
                             "    la t0, %s\n",
                             entry->getNameCString());
        } 
        else {
            dumpInstructions(m_output_file.get(),
                             "    addi t0, s0, %d\n",
                             entry->getPosition() + fp);
        }
        dumpInstructions(m_output_file.get(),
                         "    addi sp, sp, -4\n"
                         "    sw t0, 0(sp)\n");
        sp += -4;
        left = false;
    }
    else {
        if (entry->getLevel() == 0) {
            dumpInstructions(m_output_file.get(),
                             "    la  t0, %s\n"
                             "    lw  t1, 0(t0)\n"
                             "    mv  t0, t1\n",
                             entry->getNameCString());
        } 
        else {
            dumpInstructions(m_output_file.get(),
                             "    lw  t0, %d(s0)\n",
                             entry->getPosition() - fp);
        }
        dumpInstructions(m_output_file.get(),
                         "    addi sp, sp, -4\n"
                         "    sw t0, 0(sp)\n");
        sp += -4;
    }
}

void CodeGenerator::visit(AssignmentNode &p_assignment) {
    left = true;
    const_cast<VariableReferenceNode &>(p_assignment.getLvalue()).accept(*this);
    const_cast<ExpressionNode &>(p_assignment.getExpr()).accept(*this);

    dumpInstructions(m_output_file.get(),
                     "    lw t0, 0(sp)\n"
                     "    addi sp, sp, 4\n"
                     "    lw t1, 0(sp)\n"
                     "    addi sp, sp, 4\n"
                     "    sw t0, 0(t1)\n");
    sp += 8;
}

void CodeGenerator::visit(ReadNode &p_read) {
    left = true;
    p_read.visitChildNodes(*this);
    dumpInstructions(m_output_file.get(),
                     "    jal ra, readInt\n"
                     "    lw t0, 0(sp)\n"
                     "    addi sp, sp, 4\n"
                     "    sw a0, 0(t0)\n");
    sp += 4;
}

void CodeGenerator::visit(IfNode &p_if) {
    std::string l0 = "L" + std::to_string(count++);
    std::string l1 = "L" + std::to_string(count++);
    std::string l2 = "L" + std::to_string(count++);

    const_cast<ExpressionNode &>(p_if.getCondition()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    beqz  t0, %s\n"
                     "%s:\n", l1.c_str(), l0.c_str());
    sp += 4;
    const_cast<CompoundStatementNode &>(p_if.getBody()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "    j  %s\n"
                     "%s:\n", l2.c_str(), l1.c_str());
    const_cast<CompoundStatementNode &>(p_if.getElseBody()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "%s:\n", l2.c_str());
}

void CodeGenerator::visit(WhileNode &p_while) {
    std::string l0 = "L" + std::to_string(count++);
    std::string l1 = "L" + std::to_string(count++);
    std::string l2 = "L" + std::to_string(count++);

    dumpInstructions(m_output_file.get(),
                     "%s:\n", l0.c_str());
    const_cast<ExpressionNode &>(p_while.getCondition()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    beqz  t0, %s\n"
                     "%s:\n", l2.c_str(), l1.c_str());
    sp += 4;
    const_cast<CompoundStatementNode &>(p_while.getBody()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "    j  %s\n"
                     "%s:\n", l0.c_str(), l2.c_str());       
}

void CodeGenerator::visit(ForNode &p_for) {
    // Reconstruct the scope for looking up the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_for)));
    std::string l0 = "L" + std::to_string(count++);
    std::string l1 = "L" + std::to_string(count++);
    std::string l2 = "L" + std::to_string(count++);

    const_cast<DeclNode &>(p_for.getLoopVarDecl()).accept(*this);
    const_cast<AssignmentNode &>(p_for.getInitStmt()).accept(*this);
    
    dumpInstructions(m_output_file.get(), "%s:\n", l0.c_str());
    
    const_cast<VariableReferenceNode &>(p_for.getInitStmt().getLvalue()).accept(*this);
    const_cast<ConstantValueNode &>(p_for.getUpperBound()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    lw  t1, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    bge  t1, t0, %s\n"
                     "%s:\n", l2.c_str(), l1.c_str());
    sp += 8;
    const_cast<CompoundStatementNode &>(p_for.getBody()).accept(*this);
    left = true;
    const_cast<VariableReferenceNode &>(p_for.getInitStmt().getLvalue()).accept(*this);
    const_cast<VariableReferenceNode &>(p_for.getInitStmt().getLvalue()).accept(*this);
    dumpInstructions(m_output_file.get(),
                     "    li  t0, 1\n"
                     "    addi  sp, sp, -4\n"
                     "    sw  t0, 0(sp)\n"
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    lw  t1, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    add t0, t1, t0\n"
                     "    addi  sp, sp, -4\n"
                     "    sw  t0, 0(sp)\n"
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    lw  t1, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    sw  t0, 0(t1)\n");
    sp += 8;
    dumpInstructions(m_output_file.get(),
                     "    j  %s\n"
                     "%s:\n", l0.c_str(), l2.c_str());
    // Remove the entries in the hash table
    m_symbol_manager.popScope();
}

void CodeGenerator::visit(ReturnNode &p_return) {
    p_return.visitChildNodes(*this);
    dumpInstructions(m_output_file.get(),
                     "    lw  t0, 0(sp)\n"
                     "    addi  sp, sp, 4\n"
                     "    mv  a0, t0\n");
    sp += 4;
}
