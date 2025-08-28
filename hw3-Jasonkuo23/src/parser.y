%{
#include "AST/BinaryOperator.hpp"
#include "AST/CompoundStatement.hpp"
#include "AST/ConstantValue.hpp"
#include "AST/FunctionInvocation.hpp"
#include "AST/UnaryOperator.hpp"
#include "AST/VariableReference.hpp"
#include "AST/assignment.hpp"
#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include "AST/expression.hpp"
#include "AST/for.hpp"
#include "AST/function.hpp"
#include "AST/if.hpp"
#include "AST/print.hpp"
#include "AST/program.hpp"
#include "AST/read.hpp"
#include "AST/return.hpp"
#include "AST/variable.hpp"
#include "AST/while.hpp"
#include "AST/AstDumper.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#define YYLTYPE yyltype

typedef struct YYLTYPE {
    uint32_t first_line;
    uint32_t first_column;
    uint32_t last_line;
    uint32_t last_column;
} yyltype;

extern uint32_t line_num;   /* declared in scanner.l */
extern char current_line[]; /* declared in scanner.l */
extern FILE *yyin;          /* declared by lex */
extern char *yytext;        /* declared by lex */

static AstNode *root;

extern "C" int yylex(void);
static void yyerror(const char *msg);
extern int yylex_destroy(void);
%}

%code requires {
    #include "AST/BinaryOperator.hpp"
    #include "AST/CompoundStatement.hpp"
    #include "AST/ConstantValue.hpp"
    #include "AST/FunctionInvocation.hpp"
    #include "AST/UnaryOperator.hpp"
    #include "AST/VariableReference.hpp"
    #include "AST/assignment.hpp"
    #include "AST/ast.hpp"
    #include "AST/decl.hpp"
    #include "AST/expression.hpp"
    #include "AST/for.hpp"
    #include "AST/function.hpp"
    #include "AST/if.hpp"
    #include "AST/print.hpp"
    #include "AST/program.hpp"
    #include "AST/read.hpp"
    #include "AST/return.hpp"
    #include "AST/variable.hpp"
    #include "AST/while.hpp"
    }

// This guarantees that headers do not conflict when included together.
%define api.token.prefix {TOK_}

%code requires {
    class AstNode;
    class CompoundStatementNode;
}

    /* For yylval */
%union {
    /* basic semantic value */
    char *identifier;
    bool boolean;
    int integer;
    int oct_integer;
    double real;
    char *string;
    char *other;

    AstNode *node;
    std::vector<AstNode *> *nodes;
    DeclNode *decl_node;
    std::vector<DeclNode *> *decls;
    FunctionNode *func;
    std::vector<FunctionNode *> *funcs;
    CompoundStatementNode *comp_stat;
    
    ConstantValueNode *const_value_node;
    Const_value *const_value;
    
    ExpressionNode *expr;
    std::vector<ExpressionNode *> *exprs;
    ForNode *for_node;
    
    FunctionInvocationNode *func_invo;
    IfNode *if_node;
    PrintNode *print_node;
    ReturnNode *return_node;
    std::vector<VariableNode *> *variables;
    VariableReferenceNode *variable_ref;
    WhileNode *while_node;
};

%type <identifier> ProgramName ID
%type <decls> DeclarationList Declarations FormalArgs FormalArgList

%type <funcs> FunctionList Functions
%type <comp_stat> CompoundStatement ElseOrNot
%type <decl_node> Declaration FormalArg
%type <func> Function FunctionDeclaration FunctionDefinition
%type <const_value> ReturnType Type ArrType LiteralConstant
%type <variables> IdList
%type <other> ScalarType ArrDecl
%type <const_value_node> StringAndBoolean 
%type <boolean> NegOrNot
%type <node> Simple FunctionCall Statement
%type <if_node> Condition
%type <while_node> While
%type <for_node> For
%type <return_node> Return
%type <nodes> StatementList Statements
%type <variable_ref> VariableReference
%type <expr> Expression
%type <exprs> ArrRefList ArrRefs ExpressionList Expressions
%type <func_invo> FunctionInvocation

    /* Follow the order in scanner.l */

    /* Delimiter */
%token COMMA SEMICOLON COLON
%token L_PARENTHESIS R_PARENTHESIS
%token L_BRACKET R_BRACKET

    /* Operator */
%token ASSIGN
    /* TODO: specify the precedence of the following operators */
%left OR
%left AND
%right NOT
%token LESS LESS_OR_EQUAL EQUAL GREATER GREATER_OR_EQUAL NOT_EQUAL
%token PLUS MINUS
%token MULTIPLY DIVIDE MOD

    /* Keyword */
%token ARRAY BOOLEAN INTEGER REAL STRING
%token END BEGIN
%token DO ELSE FOR IF THEN WHILE
%token DEF OF TO RETURN VAR
%token FALSE TRUE
%token PRINT READ

    /* Identifier */
%token ID

    /* Literal */
%token INT_LITERAL
%token REAL_LITERAL
%token STRING_LITERAL

%%

ProgramUnit:
    Program
    |
    Function
;

Program:
    ProgramName SEMICOLON
    /* ProgramBody */
    DeclarationList FunctionList CompoundStatement
    /* End of ProgramBody */
    END {
        root = new ProgramNode(@1.first_line, @1.first_column,
                               $1, $5);

        free($1);
    }
;

ProgramName:
    ID
;

DeclarationList:
    Epsilon {
        $$ = NULL;
    }
    |
    Declarations {
        $$ = $1;
    }
;

Declarations:
    Declaration {
        std::vector<DeclNode *> *decls = new std::vector<DeclNode *>;
        decls->push_back($1);
        $$ = decls;
    }
    |
    Declarations Declaration {
        $1->push_back($2);
        $$ = $1;
    }
;

FunctionList:
    Epsilon {
        $$ = NULL;
    }
    |
    Functions {
        $$ = $1;
    }
;

Functions:
    Function {
        std::vector<FunctionNode *> *funcs = new std::vector<FunctionNode *>;
        funcs->push_back($1);
        $$ = funcs;
    }
    |
    Functions Function {
        $1->push_back($2);
        $$ = $1;
    }
;

Function:
    FunctionDeclaration {
        $$ = $1;
    }
    |
    FunctionDefinition {
        $$ = $1;
    }
;

FunctionDeclaration:
    FunctionName L_PARENTHESIS FormalArgList R_PARENTHESIS ReturnType SEMICOLON
;

FunctionDefinition:
    FunctionName L_PARENTHESIS FormalArgList R_PARENTHESIS ReturnType
    CompoundStatement
    END
;

FunctionName:
    ID
;

FormalArgList:
    Epsilon {
        $$ = NULL;
    }
    |
    FormalArgs {
        $$ = $1;
    }
;

FormalArgs:
    FormalArg {
        std::vector<DeclNode *> *decls = new std::vector<DeclNode *>;
        decls->push_back($1);
        $$ = decls;
    }
    |
    FormalArgs SEMICOLON FormalArg {
        $1->push_back($3);
        $$ = $1;
    }
;

FormalArg:
    IdList COLON Type 
;

IdList:
    ID
    |
    IdList COMMA ID
;

ReturnType:
    COLON ScalarType
    |
    Epsilon
;

    /*
       Data Types and Declarations
                                   */

Declaration:
    VAR IdList COLON Type SEMICOLON {
        std::vector<VariableNode *> *vars = new std::vector<VariableNode *>;
        for(int i = 0; i < $2->size(); ++i) {
            VariableNode *var = new VariableNode(@2.first_line, @2.first_column, $2->at(i)->name, $2->at(i)->type, NULL);
            vars->push_back(var);
        }
        $$ = new DeclNode(@1.first_line, @1.first_column, vars);
    }
    |
    VAR IdList COLON LiteralConstant SEMICOLON {
        std::vector<AstNode *> *vars = new std::vector<AstNode *>;
        char t[10];
        for(int i = 0; i < $2->size(); ++i) {
            if($4->is_int) {
                strcpy(t, "integer");
            }
            else if($4->is_float) {
                strcpy(t, "real");
            }
            else if($4->is_bool) {
                strcpy(t, "boolean");
            }
            else if($4->is_string) {
                strcpy(t, "string");
            }
            ConstantValueNode *s = new ConstantValueNode(@4.first_line, @4.first_column, *$4);
            vars->push_back(new VariableNode(@2.first_line, @2.first_column, $2->at(i)->name, t, s));
        }
    }
;

Type:
    ScalarType
    |
    ArrType
;

ScalarType:Expression
    INTEGER
    |
    REAL
    |
    STRING
    |
    BOOLEAN
;

ArrType:
    ArrDecl ScalarType
;

ArrDecl:
    ARRAY INT_LITERAL OF
    |
    ArrDecl ARRAY INT_LITERAL OF
;

LiteralConstant:
    NegOrNot INT_LITERAL
    |
    NegOrNot REAL_LITERAL
    |
    StringAndBoolean
;

NegOrNot:
    Epsilon
    |
    MINUS
;

StringAndBoolean:
    STRING_LITERAL
    |
    TRUE
    |
    FALSE
;

IntegerAndReal:
    INT_LITERAL
    |
    REAL_LITERAL
;

    /*
       Statements
                  */

Statement:
    CompoundStatement {
        $$ = $1;
    }
    |
    Simple {
        $$ = $1;
    }
    |
    Condition {
        $$ = $1;
    }
    |
    While {
        $$ = $1;
    }
    |
    For {
        $$ = $1;
    }
    |
    Return {
        $$ = $1;
    }
    |
    FunctionCall {
        $$ = $1;
    }
    |
    Epsilon {
        $$ = nullptr;
    }
;

CompoundStatement:
    BEGIN
    DeclarationList
    StatementList
    END {
        $$ = new CompoundStatementNode(@1.first_line, @1.first_column);
    }
;

Simple:
    VariableReference ASSIGN Expression SEMICOLON {
        $$ = new AssignmentNode(@1.first_line, @1.first_column, $1, $3);
    }
    |
    PRINT Expression SEMICOLON {
        $$ = new PrintNode(@1.first_line, @1.first_column, $2);
    }
    |
    READ VariableReference SEMICOLON {
        $$ = new ReadNode(@1.first_line, @1.first_column, $2);
    }
;

VariableReference:
    ID ArrRefList
;

ArrRefList:
    Epsilon
    |
    ArrRefs
;

ArrRefs:
    L_BRACKET Expression R_BRACKET
    |
    ArrRefs L_BRACKET Expression R_BRACKET
;

Condition:
    IF Expression THEN
    CompoundStatement
    ElseOrNot
    END IF {
        if($4) {
            $$ = new IfNode(@1.first_line, @1.first_column, $2, $4, $5);
        }
        else {
            $$ = new IfNode(@1.first_line, @1.first_column, $2, $4, NULL);
        }
    }
;

ElseOrNot:
    ELSE
    CompoundStatement
    |
    Epsilon
;

While:
    WHILE Expression DO
    CompoundStatement
    END DO {
        $$ = new WhileNode(@1.first_line, @1.first_column, $2, $4);
    }
;

For:
    FOR ID ASSIGN INT_LITERAL TO INT_LITERAL DO
    CompoundStatement
    END DO
;

Return:
    RETURN Expression SEMICOLON
;

FunctionCall:
    FunctionInvocation SEMICOLON
;

FunctionInvocation:
    ID L_PARENTHESIS ExpressionList R_PARENTHESIS
;

ExpressionList:
    Epsilon
    |
    Expressions
;

Expressions:
    Expression
    |
    Expressions COMMA Expression
;

StatementList:
    Epsilon {
        $$ = NULL;
    }
    |
    Statements {
        $$ = $1;
    }
;

Statements:
    Statement {
        std::vector<AstNode *> *stmts = new std::vector<AstNode *>;
        stmts->push_back($1);
        $$ = stmts;
    }
    |
    Statements Statement {
        $1->push_back($2);
        $$ = $1;
    }
;

Expression:
    L_PARENTHESIS Expression R_PARENTHESIS
    |
    MINUS Expression
    |
    Expression MULTIPLY Expression
    |
    Expression DIVIDE Expression
    |
    Expression MOD Expression
    |
    Expression PLUS Expression
    |
    Expression MINUS Expression
    |
    Expression LESS Expression
    |
    Expression LESS_OR_EQUAL Expression
    |
    Expression GREATER Expression
    |
    Expression GREATER_OR_EQUAL Expression
    |
    Expression EQUAL Expression
    |
    Expression NOT_EQUAL Expression
    |
    NOT Expression
    |
    Expression AND Expression
    |
    Expression OR Expression
    |
    IntegerAndReal
    |
    StringAndBoolean
    |
    VariableReference
    |
    FunctionInvocation
;

    /*
       misc
            */
Epsilon:
;

%%

void yyerror(const char *msg) {
    fprintf(stderr,
            "\n"
            "|-----------------------------------------------------------------"
            "---------\n"
            "| Error found in Line #%d: %s\n"
            "|\n"
            "| Unmatched token: %s\n"
            "|-----------------------------------------------------------------"
            "---------\n",
            line_num, current_line, yytext);
    exit(-1);
}

int main(int argc, const char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <filename> [--dump-ast]\n", argv[0]);
        exit(-1);
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror("fopen() failed");
        exit(-1);
    }

    yyparse();

    if (argc >= 3 && strcmp(argv[2], "--dump-ast") == 0) {
        AstDumper dumper;
        root->accept(dumper);
    }

    printf("\n"
           "|--------------------------------|\n"
           "|  There is no syntactic error!  |\n"
           "|--------------------------------|\n");

    delete root;
    fclose(yyin);
    yylex_destroy();
    return 0;
}
