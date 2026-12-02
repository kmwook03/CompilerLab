#include <stdio.h>
#include "data.h"
#include "env.h"
#include "eval.h"
#include "bop.h"

extern int yyparse(void);
Data *Env = NULL;

int main()
{
    Env = mkenv(mknil());
    Env = envset(Env, mksym("car"), mkbop(bop_car));
    Env = envset(Env, mksym("cdr"), mkbop(bop_cdr));
    Env = envset(Env, mksym("cons"), mkbop(bop_cons));
    Env = envset(Env, mksym("+"), mkbop(bop_add));
    Env = envset(Env, mksym("*"), mkbop(bop_mul));
    yyparse();
    return 0;
}
