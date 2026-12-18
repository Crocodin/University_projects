%option noyywrap yylineno
%{

#include <stdio.h>
#include "bisoning.tab.h"
extern int lex_errors;

%}

%%
"#include <iostream>"   { return INCLUDE; }
"using namespace std;"  { return USING; }
"return"                { return RETURN; }
"main"                  { return MAIN; }
"int"                   { return INT; }
"cin"                   { return CIN; }
"cout"                  { return COUT; }
"<<"                    { return LEFT_SHIFT; }
">>"                    { return RIGHT_SHIFT; }

[a-zA-Z_]+              { return ID; }
[1-9][0-9]*             { return CONST; }
[0]{1}                  { return CONST; }

[(){};,=+*-]           { return yytext[0]; }

[ \t\r\n]+             { }
.                     { 
                          printf("Lexical error line %d: invalid token '%s'\n", yylineno, yytext);
                          lex_errors++; 
                      }
%%