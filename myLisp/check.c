/* 의미 분석: AST에 대해 gradual type checking 한다.
 * 검사한 노드마다 ty 필드에 타입을 기록해 typed AST를 만든다.
 * 타입 환경의 바인딩은 (name . (type . fixed)) 형태이고,
 * type annotation이 있으면 fixed는 True다. */
#include <string.h>
#include "check.h"
#include "main.h"

Data *TEnv, *Classes;

static Data *T(char *s) { return mksym(s); }

/* 타입은 symbol이거나 시그니처 (fn RET PARAMS)이다. PARAMS는 리스트이고,
 * 가변 인자 함수라면 모든 인자의 타입을 나타내는 symbol이다. */
char *tname(Data *t) { return t->tag == TSYM ? t->sv : t->tag == TDUO ? "fn" : "any"; }

static int isany(Data *t) { return strcmp(tname(t), "any") == 0; }

Data *findclass(char *name)
{
    for (Data *c = Classes; c != Nil; c = c->cdr)
        if (strcmp(c->car->cname, name) == 0)
            return c->car;
    return NULL;
}

/* 부모 클래스로 올라가며 메서드를 찾는다.
 * 타입 검사에서는 정적 탐색에, 평가에서는 동적 디스패치에 쓴다. */
Data *findmethod(Data *cls, char *name)
{
    for (; cls; cls = cls->parent) {
        Data *m = assoc(cls->methods, name);
        if (m)
            return m->cdr;
    }
    return NULL;
}

static int isa(char *t, char *u)
{
    for (Data *c = findclass(t); c; c = c->parent)
        if (strcmp(c->cname, u) == 0)
            return 1;
    return 0;
}

/* union "a|b|c"의 멤버 중에 name이 있는지 검사한다.
 * '|'가 없으면 멤버가 하나인 union으로 본다. */
static int inunion(char *name, char *u)
{
    size_t n = strlen(name);
    char *p = u;
    for (;;) {
        size_t len = strcspn(p, "|");
        if (len == n && strncmp(p, name, n) == 0)
            return 1;
        if (p[len] == '\0')
            return 0;
        p += len + 1;
    }
}

/* 타입 t인 값을 u가 필요한 곳에 쓸 수 있는지 검사한다. 
 * u는 union일 수 있다. */
int compat(Data *t, Data *u)
{
    char *have = tname(t), *need = tname(u);
    if (isany(t) || isany(u))
        return 1;
    if (inunion(have, need))        /* 같은 타입이거나 union의 멤버임. */
        return 1;
    return isa(have, need);         /* 자식 클래스임. */
}

static Data *join(Data *a, Data *b) { return strcmp(tname(a), tname(b)) == 0 ? a : T("any"); }

static int istype(char *s)
{
    static char *prims[] = { "int", "bool", "str", "sym", "list", "vec", "set", "fn", "any", NULL };
    for (char **p = prims; *p; p++)
        if (strcmp(*p, s) == 0)
            return 1;
    return findclass(s) != NULL;
}

/* Target -> id | (id Type)을 name과 type으로 나눈다.
 * type annotation이 없으면 type은 NULL이다. */
void target(Data *t, Data **name, Data **type)
{
    *type = NULL;
    if (t->tag == TDUO && length(t) == 2 && t->cdr->car->tag == TSYM) {
        *type = t->cdr->car;
        t = t->car;
        if (!istype((*type)->sv))
            tyerr("unknown type %s", (*type)->sv);
    }
    if (t->tag != TSYM)
        tyerr("bad name in definition");
    if (iskeyword(t->sv))
        tyerr("cannot define keyword %s", t->sv);
    *name = t;
}

/* 매개변수 리스트로 (fn RET (P1 ... Pn))을 만든다. names에는 (p1 ... pn)을 담는다. */
Data *fnsig(Data *params, Data *ret, Data **names)
{
    Data *ns = Nil, *ts = Nil, **pn = &ns, **pt = &ts;
    if (!islist(params))
        tyerr("parameter list expected");
    for (; params != Nil; params = params->cdr) {
        Data *n, *t;
        target(params->car, &n, &t);
        *pn = mkduo(n, Nil);
        pn = &(*pn)->cdr;
        *pt = mkduo(t ? t : T("any"), Nil);
        pt = &(*pt)->cdr;
    }
    *names = ns;
    return list3(T("fn"), ret ? ret : T("any"), ts);
}

/* 타입 검사(인자의 타입)와 평가(값의 타입)에서 함께 쓰는 시그니처 적용 함수다.
 * 인자 개수와 타입이 맞지 않으면 오류를 발생시킨다. */
Data *applysig(char *name, Data *sig, Data *types, const char *kind)
{
    Data *ps = sig->cdr->cdr->car;
    int variadic = ps->tag == TSYM;
    if (!variadic && length(ps) != length(types))
        fail(kind, "%s: expects %d arguments, got %d", name, length(ps), length(types));
    for (int i = 1; types != Nil; types = types->cdr, i++) {
        Data *p = variadic ? ps : ps->car;
        if (!compat(types->car, p))
            fail(kind, "%s: argument %d expects %s, got %s", name, i, tname(p), tname(types->car));
        if (!variadic)
            ps = ps->cdr;
    }
    return sig->cdr->car;
}

void newcheck(Data *cls, Data *types, const char *kind)
{
    if (length(types) != length(cls->fields))
        fail(kind, "new %s: expects %d arguments, got %d", cls->cname, length(cls->fields), length(types));
    for (Data *f = cls->fields; f != Nil; f = f->cdr, types = types->cdr)
        if (!compat(types->car, f->car->cdr))
            fail(kind, "new %s: field %s expects %s, got %s", cls->cname,
                 f->car->car->sv, tname(f->car->cdr), tname(types->car));
}

void tbind(Data *env, Data *name, Data *t, int fixed)
{
    envdef(env, name, mkduo(t, fixed ? True : False));
}

static Data *chk(Data *e, Data *env);

static void need(int ok, char *form)
{
    if (!ok)
        tyerr("%s: bad syntax", form);
}

/* (= Target e): 한 번 type annotation을 붙인 이름은 그 유효 범위 안에서 타입이 고정된다.
 * 선언된 타입을 target 노드에 저장해 두어 평가 때 다시 검사한다. */
static void define(Data *env, Data *tnode, Data *t)
{
    Data *name, *ty;
    target(tnode, &name, &ty);
    Data *old = assoc(env->cdr, name->sv);
    Data *fix = old && old->cdr->cdr == True ? old->cdr->car : NULL;
    if (fix && !compat(t, fix))
        tyerr("%s: expects %s, got %s", name->sv, tname(fix), tname(t));
    if (ty && !compat(t, ty))
        tyerr("%s: expects %s, got %s", name->sv, tname(ty), tname(t));
    if (!ty)
        ty = fix;
    tnode->ty = ty;
    tbind(env, name, ty ? ty : t, ty != NULL);
}

static Data *chkbody(Data *body, Data *env)
{
    Data *t = T("void");
    for (; body != Nil; body = body->cdr)
        t = chk(body->car, env);
    return t;
}

static Data *chkargs(Data *args, Data *env)
{
    return args == Nil ? Nil : mkduo(chk(args->car, env), chkargs(args->cdr, env));
}

/* 본문보다 함수 자신의 시그니처를 먼저 바인딩해야 재귀가 된다.
 * 반환 type annotation이 없으면 본문에서 반환 타입을 추론한다. */
static void chkfn(char *name, Data *names, Data *sig, Data *body, Data *env, int annotated)
{
    Data *fr = mkenv(env), *ts = sig->cdr->cdr->car;
    for (; names != Nil; names = names->cdr, ts = ts->cdr)
        tbind(fr, names->car, ts->car, !isany(ts->car));
    Data *rt = chkbody(body, fr);
    Data **ret = &sig->cdr->car;
    if (!annotated)
        *ret = rt;
    else if (!compat(rt, *ret))
        tyerr("%s: return expects %s, got %s", name, tname(*ret), tname(rt));
}

static Data *objclass(char *form, Data *t)
{
    if (isany(t))
        return NULL;
    Data *c = findclass(tname(t));
    if (!c)
        tyerr("%s: expects object, got %s", form, tname(t));
    return c;
}

static int isdef(Data *m)
{
    return m->tag == TDUO && m->car->tag == TSYM && strcmp(m->car->sv, "def") == 0 && length(m) >= 4;
}

static Data *chkclass(Data *a, Data *env)
{
    need(a != Nil && a->car->tag == TSYM && !iskeyword(a->car->sv), "class");
    Data *name = a->car, *parent = NULL, *rest = a->cdr;
    if (rest != Nil && rest->car->tag == TSYM) {
        if (!(parent = findclass(rest->car->sv)))
            tyerr("unknown class %s", rest->car->sv);
        rest = rest->cdr;
    }
    need(rest != Nil && islist(rest->car), "class");

    Data *c = mkclass(name->sv, parent), *own = Nil, **tail = &own;
    for (Data *f = rest->car; f != Nil; f = f->cdr) {
        Data *n, *t;
        target(f->car, &n, &t);
        *tail = mkduo(mkduo(n, t ? t : T("any")), Nil);
        tail = &(*tail)->cdr;
    }
    c->fields = parent ? append(parent->fields, own) : own;
    Classes = mkduo(c, Classes);

    /* 시그니처를 먼저 모두 등록해야 본문에서 아무 메서드나 send할 수 있음. */
    for (Data *d = rest->cdr; d != Nil; d = d->cdr) {
        Data *mn, *rt, *names;
        if (!isdef(d->car))
            tyerr("class %s: only def is allowed in the body", name->sv);
        target(d->car->cdr->car, &mn, &rt);
        c->methods = mkduo(mkduo(mn, fnsig(d->car->cdr->cdr->car, rt, &names)), c->methods);
    }

    Data *cf = mkenv(env);
    tbind(cf, mksym("self"), name, 1);
    for (Data *f = c->fields; f != Nil; f = f->cdr)
        tbind(cf, f->car->car, f->car->cdr, 1);
    for (Data *d = rest->cdr; d != Nil; d = d->cdr) {
        Data *mn, *rt, *names;
        target(d->car->cdr->car, &mn, &rt);
        fnsig(d->car->cdr->cdr->car, rt, &names);
        chkfn(mn->sv, names, assoc(c->methods, mn->sv)->cdr, d->car->cdr->cdr->cdr, cf, rt != NULL);
    }
    tbind(env, name, T("any"), 0);
    return T("void");
}

static Data *chk1(Data *e, Data *env)
{
    if (e->tag == TSYM) {
        Data *b = envlook(env, e->sv);
        return b ? b->cdr->car : T("any");      /* 모르는 이름은 런타임에 검사함. */
    }
    if (e->tag != TDUO)
        return valtype(e);

    Data *h = e->car, *a = e->cdr;
    int n = length(a);
    char *k = h->tag == TSYM ? h->sv : "";

    if (strcmp(k, "=") == 0) {
        need(n == 2, k);
        define(env, a->car, chk(a->cdr->car, env));
        return T("void");
    }
    if (strcmp(k, "def") == 0) {
        Data *nm, *rt, *names, *sig;
        need(n >= 3, k);
        target(a->car, &nm, &rt);
        sig = fnsig(a->cdr->car, rt, &names);
        define(env, nm, sig);           /* a->car가 아닌 nm을 씀. (name T)의 T는 반환 타입임. */
        chkfn(nm->sv, names, sig, a->cdr->cdr, env, rt != NULL);
        return T("void");
    }
    if (strcmp(k, "lambda") == 0) {
        Data *names, *sig;
        need(n >= 2, k);
        sig = fnsig(a->car, NULL, &names);
        chkfn("lambda", names, sig, a->cdr, env, 0);
        return sig;
    }
    if (strcmp(k, "if") == 0) {
        need(n == 3, k);
        Data *c = chk(a->car, env);
        if (!compat(c, T("bool")))
            tyerr("if: condition expects bool, got %s", tname(c));
        return join(chk(a->cdr->car, env), chk(a->cdr->cdr->car, env));
    }
    if (strcmp(k, "cond") == 0) {
        Data *t = NULL;
        for (; a != Nil; a = a->cdr) {
            need(a->car->tag == TDUO && length(a->car) >= 2, k);
            Data *c = chk(a->car->car, env);
            if (!compat(c, T("bool")))
                tyerr("cond: condition expects bool, got %s", tname(c));
            Data *b = chkbody(a->car->cdr, env);
            t = t ? join(t, b) : b;
        }
        return t ? t : T("void");
    }
    if (strcmp(k, "and") == 0 || strcmp(k, "or") == 0) {
        for (int i = 1; a != Nil; a = a->cdr, i++) {
            Data *c = chk(a->car, env);
            if (!compat(c, T("bool")))
                tyerr("%s: argument %d expects bool, got %s", k, i, tname(c));
        }
        return T("bool");
    }
    if (strcmp(k, "quote") == 0) {
        need(n == 1, k);
        return valtype(a->car);
    }
    if (strcmp(k, "class") == 0)
        return chkclass(a, env);
    if (strcmp(k, "new") == 0) {
        need(n >= 1 && a->car->tag == TSYM, k);
        Data *c = findclass(a->car->sv);
        if (!c)
            tyerr("unknown class %s", a->car->sv);
        newcheck(c, chkargs(a->cdr, env), TERR);
        return T(c->cname);
    }
    if (strcmp(k, "get") == 0 || strcmp(k, "put") == 0) {
        int put = k[0] == 'p';
        need(n == 2 + put && a->cdr->car->tag == TSYM, k);
        Data *c = objclass(k, chk(a->car, env)), *f, *vt = put ? chk(a->cdr->cdr->car, env) : NULL;
        if (!c)
            return T(put ? "void" : "any");
        if (!(f = assoc(c->fields, a->cdr->car->sv)))
            tyerr("%s has no field %s", c->cname, a->cdr->car->sv);
        if (put && !compat(vt, f->cdr))
            tyerr("put: field %s expects %s, got %s", f->car->sv, tname(f->cdr), tname(vt));
        return put ? T("void") : f->cdr;
    }
    if (strcmp(k, "send") == 0) {
        need(n >= 2 && a->cdr->car->tag == TSYM, k);
        Data *c = objclass(k, chk(a->car, env)), *ts = chkargs(a->cdr->cdr, env), *sig;
        char *m = a->cdr->car->sv;
        if (!c)
            return T("any");
        if (!(sig = findmethod(c, m)))
            tyerr("%s has no method %s", c->cname, m);
        return applysig(m, sig, ts, TERR);
    }

    Data *ft = chk(h, env), *ts = chkargs(a, env);
    char *name = h->tag == TSYM ? h->sv : "function";
    if (ft->tag == TDUO)
        return applysig(name, ft, ts, TERR);
    if (strcmp(tname(ft), "fn") == 0 || isany(ft))
        return T("any");
    tyerr("%s: cannot call %s", name, tname(ft));
}

static Data *chk(Data *e, Data *env)
{
    return e->ty = chk1(e, env);
}

Data *check(Data *e, Data *env) { return chk(e, env); }
