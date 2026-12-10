
%{
#include <stdio.h>
#include "untitled_demo.tab.h"

int lex_errors = 0;

static void error(const char *msg, const char *text);
%}

%option noyywrap yylineno

ID [a-zA-Z_][a-zA-Z0-9_]*
INTEGER [0-9]+

%%

"Everything reminds me of"   { return DECLARATION; }
"I watched"                  { return READ_VARIABLE_LEFT; }
"become something else"      { return READ_VARIABLE_RIGHT; }
"How did I ever find"        { return WRITE_VARIABLE; }
"Why would"                  { return ASSIGNMENT_LEFT; }
"be"                        { return ASSIGNMENT_RIGHT; }
"loves"                      { return ADDITION; }
"hates"                      { return SUBTRACTION; }
"is gaining"                 { return MULTIPLICATION; }
"is losing"                  { return DIVISION; }

{INTEGER}                    { return INTEGER; }
{ID}                         { return ID; }

[ \t\r\n]+                   { /* ignore whitespace */ }

.                            { error("unknown character", yytext); }

%%

static void error(const char *msg, const char *text) {
    fprintf(stderr, "Line %d: lexical error: %s '%s'\n", yylineno, msg, text);
    lex_errors++;
}
