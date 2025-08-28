%{
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

extern int32_t line_num;    /* declared in scanner.l */
extern char current_line[]; /* declared in scanner.l */
extern FILE *yyin;          /* declared by lex */
extern char *yytext;        /* declared by lex */

extern int yylex(void);
static void yyerror(const char *msg);
extern int yylex_destroy(void);
%}

%token ',' ';' ':' '(' ')' '{' '}' '[' ']'
%token ASSIGN VAR ARRAY BOOLEAN INTEGER REAL STRING TRUE FALSE WHILE DO IF THEN ELSE FOR TO BE END PRINT READ RETURN OF DEF 
%token ID INTCONST FPCONST SCIENTIFIC STRINGCONST OCTCONST
%left OR
%left AND
%left NOT
%left LT LE GT GE NE EQ
%left '+' '-'
%left '*' '/' '%'

%%

ProgramUnit: Program | Func;

Program: ID ';' Declar Func_list Compd_stat END;
Func_list:  | Func Func_list;

Func: Func_dec | Func_def;
Func_dec: Func_header ';';
Func_def: Func_header Compd_stat END;
Func_header: ID '(' Formal_aug ')' | ID '(' Formal_aug ')' ':' sc_type;
Formal_aug:  | id_list ':' type | id_list ':' type ';' Formal_aug;

Declar:  | Declar VAR id_list ':' type ';' | VAR id_list ':' type ';' | Declar VAR id_list ':' const_declar ';' | VAR id_list ':' const_declar ';';
const_declar: INTCONST | '-' INTCONST | Real_liter | '-' Real_liter | STRINGCONST | TRUE | FALSE;

Compd_stat: BE Declar Stat END;
Stat:  | Statements Stat;

type: sc_type | arr_type;
sc_type: INTEGER | REAL | STRING | BOOLEAN;
arr_type: ARRAY INTCONST OF type;

Statements: Simple_stat | Cond_stat | Func_state | Loop_state | Return_stat | Compd_stat;

Simple_stat: Var_ref ASSIGN Expr ';' | PRINT Expr ';' | READ Expr ';';
Cond_stat: IF Expr THEN Compd_stat Else_stat END IF;
Else_stat:  | ELSE Compd_stat;
Func_state: Func_call ';';
Loop_state: WHILE Expr DO Compd_stat END DO | FOR ID ASSIGN Int_liter TO Int_liter DO Compd_stat END DO;
Return_stat: RETURN Expr ';' | RETURN ';';

Var_ref: ID Arr_ref;
Arr_ref:  | '[' Expr ']' | Arr_ref '[' Expr ']';

Expr: Expr OR Expr | Expr AND Expr | '-' Expr | NOT Expr | Expr LT Expr | Expr LE Expr | Expr NE Expr | Expr GE Expr | Expr GT Expr | Expr EQ Expr 
| Expr '+' Expr | Expr '-' Expr | Expr '*' Expr | Expr '/' Expr | Expr '%' Expr | '(' Expr ')' |  Liter_const | Var_ref | Func_call;

Liter_const: Int_liter | Real_liter | STRINGCONST | TRUE | FALSE;
Int_liter: OCTCONST | INTCONST;
Real_liter: FPCONST | SCIENTIFIC;

Func_call: ID Func_arg;
Func_arg: '(' Arg_list ')';
Arg_list:  | Expr | Expr ',' Arg_list; 

id_list: ID | id_list ',' ID;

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
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        exit(-1);
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror("fopen() failed");
        exit(-1);
    }

    yyparse();

    fclose(yyin);
    yylex_destroy();

    printf("\n"
           "|--------------------------------|\n"
           "|  There is no syntactic error!  |\n"
           "|--------------------------------|\n");
    return 0;
}