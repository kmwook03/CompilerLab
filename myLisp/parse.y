%{
#include <stdio.h>
#include "main.h"

int yylex(void);
void yyerror(const char *s);
extern int yylineno;
%}
%union {
    Data *d;
}
%token <d> KEYWORD ID INTEGER BOOLEAN STRING
%type  <d> Exps Exp Atom List Vector Set
%%
Program :
        | Program Exp      { run($2); }
        ;
Exps    :                  { $$ = Nil; }
        | Exp Exps         { $$ = mkduo($1, $2); }
        ;
Exp     : Atom
        | List
        | Vector
        | Set
        ;
Atom    : KEYWORD
        | ID
        | INTEGER
        | BOOLEAN
        | STRING
        ;
List    : '(' Exps ')'     { $$ = $2; }
        ;
Vector  : '[' Exps ']'     { $$ = mkduo(mksym("vec"), $2); }
        ;
Set     : '{' Exps '}'     { $$ = mkduo(mksym("set"), $2); }
        ;
%%
void yyerror(const char *s)
{
    printf("%s at line %d\n", s, yylineno);
}
