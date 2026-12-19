#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "eval.h"
#include "main.h"

Data *Env;

static Data *vtypes(Data *vs)
{
    return vs == Nil ? Nil : mkduo(valtype(vs->car), vtypes(vs->cdr));
}

static Data *evlist(Data *l, Data *env)
{
    return l == Nil ? Nil : mkduo(eval(l->car, env), evlist(l->cdr, env));
}

static Data *evbody(Data *body, Data *env)
{
    Data *v = Void;
    for (; body != Nil; body = body->cdr) {
        v = eval(body->car, env);
    }
    return v;
}

static int truth(Data *v, char *form)
{
    if (v->tag != TBOOL) {
        rterr("%s: condition expects bool, got %s", form, tname(valtype(v)));
    }
    return v->iv;
}

static Data *apply(Data *f, Data *args, Data *penv)
{
    if (f->tag != TFN && f->tag != TBOP) {
        rterr("cannot call %s", tname(valtype(f)));
    }
    applysig(f->fname, f->sig, vtypes(args), ERR);
    if (f->tag == TBOP) {
        return f->bop(args);
    }
    Data *fr = mkenv(penv ? penv : f->env);
    for (Data *p = f->params; p != Nil; p = p->cdr, args = args->cdr) {
        envdef(fr, p->car, args->car);
    }
    Data *v = evbody(f->body, fr), *ret = f->sig->cdr->car;
    if (!compat(valtype(v), ret)) {
        rterr("%s: return expects %s, got %s", f->fname, tname(ret), tname(valtype(v)));
    }
    return v;
}

static Data *mkclosure(Data *d, Data *env)
{
    Data *nm, *rt, *names;
    target(d->car, &nm, &rt);
    Data *sig = fnsig(d->cdr->car, rt, &names);
    return mkfn(nm->sv, sig, names, d->cdr->cdr, env);
}

static Data *slot(Data *o, Data *f, char *form)
{
    if (o->tag != TOBJ) {
        rterr("%s: expects object, got %s", form, tname(valtype(o)));
    }
    Data *s = assoc(o->slots, f->sv);
    if (!s) {
        rterr("%s has no field %s", o->cls->cname, f->sv);
    }
    return s;
}

static Data *evclass(Data *a, Data *env)
{
    Data *rest = a->cdr, *parent = NULL;
    if (rest->car->tag == TSYM) {
        parent = envlook(env, rest->car->sv)->cdr;
        rest = rest->cdr;
    }
    Data *c = mkclass(a->car->sv, parent);
    c->fields = findclass(c->cname)->fields;
    for (Data *d = rest->cdr; d != Nil; d = d->cdr) {
        Data *m = mkclosure(d->car->cdr, env);
        c->methods = mkduo(mkduo(mksym(m->fname), m), c->methods);
    }
    envdef(env, a->car, c);
    return Void;
}

static Data *evnew(Data *a, Data *env)
{
    Data *b = envlook(env, a->car->sv), *c = b ? b->cdr : Nil, *args, *slots = Nil, **tail = &slots;
    if (c->tag != TCLASS) {
        rterr("%s is not a class", a->car->sv);
    }
    args = evlist(a->cdr, env);
    newcheck(c, vtypes(args), ERR);
    Data *o = mkcoll(TOBJ);
    for (Data *f = c->fields; f != Nil; f = f->cdr, args = args->cdr) {
        *tail = mkduo(mkduo(f->car->car, args->car), Nil);
        tail = &(*tail)->cdr;
    }
    o->cls = c;
    o->slots = slots;
    return o;
}

static Data *evsend(Data *a, Data *env)
{
    Data *o = eval(a->car, env), *m;
    char *name = a->cdr->car->sv;
    if (o->tag != TOBJ) {
        rterr("send: expects object, got %s", tname(valtype(o)));
    }
    if (!(m = findmethod(o->cls, name))) {
        rterr("%s has no method %s", o->cls->cname, name);
    }
    Data *fe = mkenv(m->env);
    envdef(fe, mksym("self"), o);
    return apply(m, evlist(a->cdr->cdr, env), mkduo(fe, o->slots));
}

Data *eval(Data *e, Data *env)
{
    if (e->tag == TSYM) {
        Data *b = envlook(env, e->sv);
        if (!b) {
            rterr("undefined variable %s", e->sv);
        }
        return b->cdr;
    }
    if (e->tag != TDUO) {
        return e;
    }

    Data *h = e->car, *a = e->cdr;
    char *k = h->tag == TSYM ? h->sv : "";

    if (strcmp(k, "=") == 0) {
        Data *nm, *rt, *v = eval(a->cdr->car, env), *req = a->car->ty;
        target(a->car, &nm, &rt);
        if (req && !compat(valtype(v), req)) {
            rterr("%s: expects %s, got %s", nm->sv, tname(req), tname(valtype(v)));
        }
        envdef(env, nm, v);
        return Void;
    }
    if (strcmp(k, "def") == 0) {
        Data *f = mkclosure(a, env);
        envdef(env, mksym(f->fname), f);
        return Void;
    }
    if (strcmp(k, "lambda") == 0) {
        Data *names, *sig = fnsig(a->car, NULL, &names);
        return mkfn("lambda", sig, names, a->cdr, env);
    }
    if (strcmp(k, "if") == 0) {
        return eval(truth(eval(a->car, env), k) ? a->cdr->car : a->cdr->cdr->car, env);
    }
    if (strcmp(k, "cond") == 0) {
        for (; a != Nil; a = a->cdr) {
            if (truth(eval(a->car->car, env), k)) {
                return evbody(a->car->cdr, env);
            }
        }
        return Void;
    }
    if (strcmp(k, "and") == 0 || strcmp(k, "or") == 0) {
        int isor = k[0] == 'o';
        for (; a != Nil; a = a->cdr) {
            if (truth(eval(a->car, env), k) == isor) {
                return mkbool(isor);
            }
        }
        return mkbool(!isor);
    }
    if (strcmp(k, "quote") == 0) {
        return a->car;
    }
    if (strcmp(k, "class") == 0) {
        return evclass(a, env);
    }
    if (strcmp(k, "new") == 0) {
        return evnew(a, env);
    }
    if (strcmp(k, "get") == 0) {
        return slot(eval(a->car, env), a->cdr->car, k)->cdr;
    }
    if (strcmp(k, "put") == 0) {
        Data *o = eval(a->car, env), *s = slot(o, a->cdr->car, k), *v = eval(a->cdr->cdr->car, env);
        Data *ft = assoc(o->cls->fields, s->car->sv)->cdr;
        if (!compat(valtype(v), ft)) {
            rterr("put: field %s expects %s, got %s", s->car->sv, tname(ft), tname(valtype(v)));
        }
        s->cdr = v;
        return Void;
    }
    if (strcmp(k, "send") == 0) {
        return evsend(a, env);
    }

    Data *f = eval(h, env);
    return apply(f, evlist(a, env), NULL);
}

#define A0 (a->car)
#define A1 (a->cdr->car)
#define A2 (a->cdr->cdr->car)
#define ARITH(f, op) static Data *f(Data *a) { return mkint(A0->iv op A1->iv); }
#define CMP(f, op)   static Data *f(Data *a) { return mkbool(A0->iv op A1->iv); }

ARITH(b_plus, +) ARITH(b_sub, -) ARITH(b_mul, *)
CMP(b_lt, <) CMP(b_gt, >) CMP(b_le, <=) CMP(b_ge, >=)

static Data *b_div(Data *a)
{
    if (A1->iv == 0) {
        rterr("/: division by zero");
    }
    return mkint(A0->iv / A1->iv);
}

static Data *b_mod(Data *a)
{
    if (A1->iv == 0) {
        rterr("%%: division by zero");
    }
    return mkint(A0->iv % A1->iv);
}

static Data *b_eq(Data *a) { return mkbool(equal(A0, A1)); }
static Data *b_ne(Data *a) { return mkbool(!equal(A0, A1)); }
static Data *b_not(Data *a) { return mkbool(!A0->iv); }
static Data *b_list(Data *a) { return a; }
static Data *b_cons(Data *a) { return mkduo(A0, A1); }
static Data *b_null(Data *a) { return mkbool(A0 == Nil); }

static Data *b_car(Data *a)
{
    if (A0 == Nil) {
        rterr("car: empty list");
    }
    return A0->car;
}

static Data *b_cdr(Data *a)
{
    if (A0 == Nil) {
        rterr("cdr: empty list");
    }
    return A0->cdr;
}

static Data *b_len(Data *a)
{
    Data *x = A0;
    return mkint(x->tag == TSTR ? (long)strlen(x->sv) : islist(x) ? length(x) : x->n);
}

static Data *b_print(Data *a)
{
    for (; a != Nil; a = a->cdr) {
        prdata(a->car, 1);
        if (a->cdr != Nil) {
            putchar(' ');
        }
    }
    putchar('\n');
    return Void;
}

static Data *b_read(Data *a)
{
    char buf[1024], *end;
    (void)a;
    fflush(stdout);
    if (!fgets(buf, sizeof buf, stdin)) {
        rterr("read: end of input");
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    long n = strtol(buf, &end, 10);
    return *buf && !*end ? mkint(n) : mkstr(strdup(buf));
}

static Data *b_vec(Data *a)
{
    Data *v = mkcoll(TVEC);
    for (; a != Nil; a = a->cdr) {
        cpush(v, a->car);
    }
    return v;
}

static long nthidx(Data *a, char *name)
{
    if (A1->iv < 0 || A1->iv >= A0->n) {
        rterr("%s: index %ld out of range", name, A1->iv);
    }
    return A1->iv;
}

static Data *b_nth(Data *a) { return A0->items[nthidx(a, "nth")]; }
static Data *b_setnth(Data *a) { A0->items[nthidx(a, "setnth")] = A2; return Void; }
static Data *b_push(Data *a) { cpush(A0, A1); return Void; }

static Data *b_set(Data *a)
{
    Data *s = mkcoll(TSET);
    for (; a != Nil; a = a->cdr) {
        sadd(s, a->car);
    }
    return s;
}

static Data *setop(Data *x, Data *y, int keep_in_y)
{
    Data *r = mkcoll(TSET);
    for (int i = 0; i < x->n; i++) {
        if ((cfind(y, x->items[i]) >= 0) == keep_in_y) {
            cpush(r, x->items[i]);
        }
    }
    return r;
}

static Data *b_has(Data *a) { return mkbool(cfind(A0, A1) >= 0); }
static Data *b_inter(Data *a) { return setop(A0, A1, 1); }
static Data *b_diff(Data *a) { return setop(A0, A1, 0); }

static Data *copyset(Data *s) { return setop(s, mkcoll(TSET), 0); }

static Data *b_union(Data *a)
{
    Data *r = copyset(A0);
    for (int i = 0; i < A1->n; i++) {
        sadd(r, A1->items[i]);
    }
    return r;
}

static Data *b_add(Data *a)
{
    Data *r = copyset(A0);
    sadd(r, A1);
    return r;
}

static Data *b_elems(Data *a)
{
    Data *l = Nil;
    for (int i = A0->n; i-- > 0; ) {
        l = mkduo(A0->items[i], l);
    }
    return l;
}

static struct { char *name; char *sig; Bop fn; } builtins[] = {
    { "+",      "int int -> int",           b_plus },
    { "-",      "int int -> int",           b_sub },
    { "*",      "int int -> int",           b_mul },
    { "/",      "int int -> int",           b_div },
    { "%",      "int int -> int",           b_mod },
    { "<",      "int int -> bool",          b_lt },
    { ">",      "int int -> bool",          b_gt },
    { "<=",     "int int -> bool",          b_le },
    { ">=",     "int int -> bool",          b_ge },
    { "==",     "any any -> bool",          b_eq },
    { "!=",     "any any -> bool",          b_ne },
    { "not",    "bool -> bool",             b_not },

    { "list",   "*any -> list",             b_list },
    { "car",    "list -> any",              b_car },
    { "cdr",    "list -> list",             b_cdr },
    { "cons",   "any list -> list",         b_cons },
    { "null",   "list -> bool",             b_null },
    { "len",    "list|vec|set|str -> int",  b_len },

    { "print",  "*any -> void",             b_print },
    { "read",   "-> any",                   b_read },

    { "vec",    "*any -> vec",              b_vec },
    { "nth",    "vec int -> any",           b_nth },
    { "setnth", "vec int any -> void",      b_setnth },
    { "push",   "vec any -> void",          b_push },

    { "set",    "*any -> set",              b_set },
    { "has",    "set any -> bool",          b_has },
    { "add",    "set any -> set",           b_add },
    { "union",  "set set -> set",           b_union },
    { "inter",  "set set -> set",           b_inter },
    { "diff",   "set set -> set",           b_diff },
    { "elems",  "vec|set -> list",          b_elems },
};

static Data *parsesig(char *s)
{
    char buf[64];
    strcpy(buf, s);
    Data *ps = Nil, **tail = &ps;
    for (char *t = strtok(buf, " "); strcmp(t, "->") != 0; t = strtok(NULL, " ")) {
        if (*t == '*') {
            ps = mksym(t + 1);
        } else {
            *tail = mkduo(mksym(t), Nil);
            tail = &(*tail)->cdr;
        }
    }
    return list3(mksym("fn"), mksym(strtok(NULL, " ")), ps);
}

void init(void)
{
    Env = mkenv(Nil);
    TEnv = mkenv(Nil);
    Classes = Nil;
    for (size_t i = 0; i < sizeof builtins / sizeof builtins[0]; i++) {
        Data *sig = parsesig(builtins[i].sig), *name = mksym(builtins[i].name);
        envdef(Env, name, mkbop(builtins[i].name, sig, builtins[i].fn));
        tbind(TEnv, name, sig, 0);
    }
}
