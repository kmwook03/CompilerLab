#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cgen.h"
#include "tab.h"

int code_gen(Data *pgm, Data *tab)
{
    for (; !isnil(pgm); pgm = snd(pgm)) {
        Data *e = fst(pgm);
        if (isduo(e) && issymbol(fst(e)) && strcmp(fst(e)->sv, "=") == 0) {
            code_r(fst(snd(snd(e))), tab);
            printf("str %d\n", code_l(fst(snd(e)), tab));
        } else {
            code_r(e, tab);
            puts("out");
        }
    }
    puts("stp");
    return 0;
}

int code_l(Data *var, Data *tab)
{
    Data *addr = tabget(tab, var);
    if (addr == NULL) {
        int n = 3;
        for (Data *b = snd(tab); !isnil(b); b = snd(b))
            n++;
        addr = mknat(n);
        tabset(tab, var, addr);
    }
    return addr->nv;
}

int code_r(Data *exp, Data *tab)
{
    if (exp->tag == TNAT) {
        printf("ldc %u\n", exp->nv);
    } else if (issymbol(exp)) {
        Data *addr = tabget(tab, exp);
        if (addr == NULL) {
            fprintf(stderr, "undefined variable: %s\n", exp->sv);
            exit(1);
        }
        printf("lda %u\nind\n", addr->nv);
    } else {
        char op = fst(exp)->sv[0];
        char *ins = op == '+' ? "add" : op == '-' ? "sub" : op == '*' ? "mul" : "div";
        code_r(fst(snd(exp)), tab);
        for (Data *a = snd(snd(exp)); !isnil(a); a = snd(a)) {
            code_r(fst(a), tab);
            puts(ins);
        }
    }
    return 0;
}
