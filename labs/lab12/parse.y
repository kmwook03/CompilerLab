%{
#include <stdio.h>
#include "data.h"
#include "tab.h"
#include "cgen.h"

int yylex();
int yyerror(char *s);
%}
%union {
    int  ival;
    char *sval;
    Data *pval;
}
%token <ival> NUM
%token <sval> VAR SYM
%type <pval> Expr Atom List Exprs
%%
Prog  : Exprs { code_gen($1, mktab(mknil())); }
      ;
Exprs :            { $$ = mknil(); }
      | Expr Exprs { $$ = mkduo($1, $2); }
      ;
Expr  : Atom { $$ = $1; }
      | List { $$ = $1; }
      ;
Atom  : NUM { $$ = mknat($1); }
      | VAR { $$ = mksym($1); }
      | SYM { $$ = mksym($1); }
      ;
List  : '(' Exprs ')' { $$ = $2; }
      ;
%%
int yyerror(char *s)
{
    printf("%s\n", s);
    return 0;
}
