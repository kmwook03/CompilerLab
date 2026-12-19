#include <stdlib.h>
#include <string.h>
#include "data.h"
#include "check.h"

static Data nil_ = { .tag = TNIL }, void_ = { .tag = TVOID };
static Data true_ = { .tag = TBOOL, .iv = 1 }, false_ = { .tag = TBOOL, .iv = 0 };
Data *Nil = &nil_, *Void = &void_, *True = &true_, *False = &false_;

static Data *alloc(Tag tag)
{
    Data *d = calloc(1, sizeof(Data));
    d->tag = tag;
    return d;
}

Data *mkint(long n) { Data *d = alloc(TINT); d->iv = n; return d; }
Data *mkbool(int b) { return b ? True : False; }
Data *mkstr(char *s) { Data *d = alloc(TSTR); d->sv = s; return d; }
Data *mksym(char *s) { Data *d = alloc(TSYM); d->sv = strdup(s); return d; }
Data *mkduo(Data *a, Data *b)
{
    Data *d = alloc(TDUO);
    d->car = a;
    d->cdr = b;
    return d;
}
Data *list3(Data *a, Data *b, Data *c) { return mkduo(a, mkduo(b, mkduo(c, Nil))); }
Data *mkcoll(Tag tag) { return alloc(tag); }

void cpush(Data *c, Data *x)
{
    if (c->n == c->cap) {
        c->cap = c->cap ? c->cap * 2 : 4;
        c->items = realloc(c->items, c->cap * sizeof(Data *));
    }
    c->items[c->n++] = x;
}

int cfind(Data *c, Data *x)
{
    for (int i = 0; i < c->n; i++) {
        if (equal(c->items[i], x)) {
            return i;
        }
    }
    return -1;
}

void sadd(Data *s, Data *x)
{
    if (cfind(s, x) < 0) {
        cpush(s, x);
    }
}

Data *mkfn(char *name, Data *sig, Data *params, Data *body, Data *env)
{
    Data *d = alloc(TFN);
    d->fname = name;
    d->sig = sig;
    d->params = params;
    d->body = body;
    d->env = env;
    return d;
}

Data *mkbop(char *name, Data *sig, Bop fn)
{
    Data *d = alloc(TBOP);
    d->fname = name;
    d->sig = sig;
    d->bop = fn;
    return d;
}

Data *mkclass(char *name, Data *parent)
{
    Data *d = alloc(TCLASS);
    d->cname = name;
    d->parent = parent;
    d->fields = d->methods = Nil;
    return d;
}

int islist(Data *d) { return d->tag == TNIL || d->tag == TDUO; }

int length(Data *l)
{
    int n = 0;
    for (; l->tag == TDUO; l = l->cdr) {
        n++;
    }
    return n;
}

Data *append(Data *a, Data *b)
{
    return a == Nil ? b : mkduo(a->car, append(a->cdr, b));
}

Data *assoc(Data *alist, char *name)
{
    for (; alist != Nil; alist = alist->cdr) {
        if (strcmp(alist->car->car->sv, name) == 0) {
            return alist->car;
        }
    }
    return NULL;
}

Data *mkenv(Data *up) { return mkduo(up, Nil); }

Data *envlook(Data *env, char *name)
{
    for (; env != Nil; env = env->car) {
        Data *b = assoc(env->cdr, name);
        if (b) {
            return b;
        }
    }
    return NULL;
}

void envdef(Data *env, Data *name, Data *v)
{
    env->cdr = mkduo(mkduo(name, v), env->cdr);
}

int iskeyword(char *s)
{
    static char *kws[] = { "=", "+", "-", "*", "/", "%", "<", ">", "<=", ">=", "==", "!=",
                           "def", "lambda", "if", "cond", "and", "or", "quote",
                           "class", "new", "get", "put", "send", NULL };
    for (char **k = kws; *k; k++) {
        if (strcmp(*k, s) == 0) {
            return 1;
        }
    }
    return 0;
}

int equal(Data *a, Data *b)
{
    if (a == b) {
        return 1;
    }
    if (a->tag != b->tag) {
        return 0;
    }
    switch (a->tag) {
    case TINT: case TBOOL:
        return a->iv == b->iv;
    case TSTR: case TSYM:
        return strcmp(a->sv, b->sv) == 0;
    case TDUO:
        return equal(a->car, b->car) && equal(a->cdr, b->cdr);
    case TVEC:
        if (a->n != b->n) {
            return 0;
        }
        for (int i = 0; i < a->n; i++) {
            if (!equal(a->items[i], b->items[i])) {
                return 0;
            }
        }
        return 1;
    case TSET:
        if (a->n != b->n) {
            return 0;
        }
        for (int i = 0; i < a->n; i++) {
            if (cfind(b, a->items[i]) < 0) {
                return 0;
            }
        }
        return 1;
    default:
        return 0;
    }
}

Data *valtype(Data *v)
{
    static char *names[] = { "int", "bool", "str", "sym", "list", "list", "vec", "set",
                             "fn", "fn", "class", "", "void" };
    return mksym(v->tag == TOBJ ? v->cls->cname : names[v->tag]);
}

static void prlist(Data *l)
{
    putchar('(');
    for (; l != Nil; l = l->cdr) {
        prdata(l->car, 0);
        if (l->cdr != Nil) {
            putchar(' ');
        }
    }
    putchar(')');
}

static void prcoll(Data *c, char open, char close)
{
    putchar(open);
    for (int i = 0; i < c->n; i++) {
        if (i) {
            putchar(' ');
        }
        prdata(c->items[i], 0);
    }
    putchar(close);
}

void prdata(Data *d, int raw)
{
    switch (d->tag) {
    case TINT:   printf("%ld", d->iv); break;
    case TBOOL:  printf(d->iv ? "#t" : "#f"); break;
    case TSTR:   printf(raw ? "%s" : "\"%s\"", d->sv); break;
    case TSYM:   printf("%s", d->sv); break;
    case TNIL:   case TDUO: prlist(d); break;
    case TVEC:   prcoll(d, '[', ']'); break;
    case TSET:   prcoll(d, '{', '}'); break;
    case TFN:    case TBOP: printf("#<fn>"); break;
    case TCLASS: printf("#<class %s>", d->cname); break;
    case TOBJ:
        printf("#<%s", d->cls->cname);
        for (Data *s = d->slots; s != Nil; s = s->cdr) {
            printf(" %s=", s->car->car->sv);
            prdata(s->car->cdr, 0);
        }
        putchar('>');
        break;
    case TVOID:  break;
    }
}

void prtyped(Data *e)
{
    if (e->tag == TDUO) {
        putchar('(');
        for (Data *l = e; l != Nil; l = l->cdr) {
            prtyped(l->car);
            if (l->cdr != Nil) {
                putchar(' ');
            }
        }
        putchar(')');
    } else {
        prdata(e, 0);
    }
    if (e->ty) {
        printf(":%s", tname(e->ty));
    }
}
