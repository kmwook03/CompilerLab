#include <setjmp.h>
#include <stdarg.h>
#include <string.h>
#include "check.h"
#include "eval.h"
#include "main.h"

extern FILE *yyin;
int yyparse(void);

static jmp_buf Jmp;
static int Typed;

void fail(const char *kind, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    printf("%s", kind);
    vprintf(fmt, ap);
    putchar('\n');
    va_end(ap);
    longjmp(Jmp, 1);
}

void run(Data *e)
{
    Data *tenv = TEnv->cdr, *classes = Classes;
    if (setjmp(Jmp)) {
        TEnv->cdr = tenv;
        Classes = classes;
        return;
    }
    check(e, TEnv);
    if (Typed) {
        printf("; ");
        prtyped(e);
        putchar('\n');
    }
    Data *v = eval(e, Env);
    if (v->tag != TVOID) {
        prdata(v, 0);
        putchar('\n');
    }
}

int main(int argc, char **argv)
{
    int i = 1;
    if (i < argc && strcmp(argv[i], "-t") == 0) {
        Typed = 1;
        i++;
    }
    if (i < argc && !(yyin = fopen(argv[i], "r"))) {
        perror(argv[i]);
        return 1;
    }
    init();
    return yyparse();
}
