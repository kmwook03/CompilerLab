#include <string.h>
#include "data.h"
#include "env.h"
#include "eval.h"
#include "bop.h"

Data *eval(Data *exp, Data *env)
{
    if (issymbol(exp)) {
        Data *value = envget(env, exp);
        return value ? value : mksym("_UNDEFINED_");
    } else if (isatom(exp) || isnil(exp)) {
        return exp;
    } else if (iskeyword(fst(exp))) {
        return evalkw(fst(exp), snd(exp), env);
    } else {
        Data *fn = eval(fst(exp), env);
        if (fn != NULL && isbop(fn)) {
            return evalbop(fn, snd(exp), env);
        }
        return NULL;
    }
}

Data *evalkw(Data *keyword, Data *args, Data *env)
{
    if (strcmp(keyword->sv, "quote") == 0) {
        return fst(args);  
    } else { 
        Data *value = eval(fst(snd(args)), env);
        if (value == NULL) {
            return NULL;
        }
        envset(env, fst(args), value);
        return NULL;
    }
}

static Data *evlist(Data *args, Data *env)
{
    if (isnil(args)) {
        return args;
    }
    Data *first = eval(fst(args), env);
    Data *rest = evlist(snd(args), env);
    if (first == NULL || rest == NULL) {
        return NULL;
    }
    return mkduo(first, rest);
}

Data *evalbop(Data *bop, Data *args, Data *env)
{
    Data *as = evlist(args, env);
    if (as == NULL) {
        return NULL;
    }
    return bop->fv(as);
}
