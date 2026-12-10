%{

#include <stdio.h>
#include <stdlib.h>

int yylex(void);
void yyerror(const char *s);

extern int yylineno;
extern int lex_errors;
extern FILE *yyin;

%}

%define parse.error verbose

%token DECLARATION READ_VARIABLE_LEFT READ_VARIABLE_RIGHT WRITE_VARIABLE ASSIGNMENT_LEFT ASSIGNMENT_RIGHT ADDITION SUBTRACTION MULTIPLICATION DIVISION
%token ID INTEGER

%%

start_of_song:
    list_of_verses
    ;

list_of_verses:
    verse
    | verse list_of_verses
    ;

verse:
    declaration
    | read_variable
    | write_variable
    | assignment
    ;

declaration:
    DECLARATION ID
    ;

read_variable:
    READ_VARIABLE_LEFT ID READ_VARIABLE_RIGHT
    ;

write_variable:
    WRITE_VARIABLE expression_list
    ;

assignment:
    ASSIGNMENT_LEFT ID ASSIGNMENT_RIGHT expression_list
    ;

expression_list:
    term arithmetic_op expression_list
    | term
    ;

arithmetic_op:
	ADDITION
	| SUBTRACTION
	| MULTIPLICATION
	| DIVISION
	;

term:
	ID
	| INTEGER
	;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Line %d: %s\n", yylineno, s);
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
