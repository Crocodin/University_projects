%{

#include <stdio.h>
#include <stdlib.h>
int yylex(void);
void yyerror(const char *s);
extern int yylineno;
extern FILE *yyin;
int lex_errors = 0;

%}

%token INCLUDE USING MAIN INT CIN COUT ID CONST LEFT_SHIFT RIGHT_SHIFT RETURN

%%
program: 
  INCLUDE USING INT MAIN '(' ')' '{' instr_list RETURN CONST ';' '}'
  ;

instr_list: 
  instr
  | instr instr_list
  ;

instr: instr_declare
  | instr_atr
  | instr_cin
  | instr_cout
  ;

instr_declare: 
  INT ID ';' 
  ;

instr_atr: 
  ID '=' expr ';' 
  ;

expr: 
  operand | operand type_expr expr
  ;

type_expr:
  '+'
  | '-'
  | '*'
  ;

operand: 
  ID
  | CONST
  ;

instr_cin: 
  CIN RIGHT_SHIFT ID ';' 
  ;

instr_cout: 
  COUT LEFT_SHIFT expr ';' 
  ;
%%

void yyerror(const char *s) {
    printf("Syntax error line %d: %s\n", yylineno, s);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s program.txt\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "r");

    if (f == NULL) {
        fprintf(stderr, "Cannot open file '%s'.\n", argv[1]);
        return 1;
    }

    yyin = f;

    int rc = yyparse();

    fclose(f);

    if (rc == 0 && lex_errors == 0) {
        printf("The program is syntactically correct.\n");
    } else {
        printf("The program has errors.\n");
    }

    return rc != 0 || lex_errors != 0;
}
