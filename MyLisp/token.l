%{
#include <stdlib.h>
#include <string.h>
#include "data.h"
#include "y.tab.h"
%}
%option yylineno noyywrap nounput noinput
digit   [0-9]
letter  [a-zA-Z]
%%
"="|"+"|"-"|"*"|"/"|"%"|"<"|">"|"<="|">="|"=="|"!="   { yylval.d = mksym(yytext); return KEYWORD; }
"def"|"lambda"|"if"|"cond"|"and"|"or"|"quote"         { yylval.d = mksym(yytext); return KEYWORD; }
"class"|"new"|"get"|"put"|"send"                      { yylval.d = mksym(yytext); return KEYWORD; }
"#t"                        { yylval.d = True; return BOOLEAN; }
"#f"                        { yylval.d = False; return BOOLEAN; }
{letter}({letter}|{digit})* { yylval.d = mksym(yytext); return ID; }
-?{digit}+                  { yylval.d = mkint(atol(yytext)); return INTEGER; }
\"[^"\n]*\"|'[^'\n]*'       { yylval.d = mkstr(strndup(yytext + 1, yyleng - 2)); return STRING; }
;[^\n]*                     ;
[ \t\r\n]+                  ;
[()\[\]{}]                  { return yytext[0]; }
.                           { printf("error: illegal character '%c' at line %d\n", yytext[0], yylineno); }
%%
