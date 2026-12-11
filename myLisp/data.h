#ifndef DATA_H
#define DATA_H

#include <stdio.h>

typedef enum { TINT, TBOOL, TSTR, TSYM, TNIL, TDUO, TVEC, TSET,
               TFN, TBOP, TCLASS, TOBJ, TVOID } Tag;

typedef struct Data Data;
typedef Data *(*Bop)(Data *args);

struct Data {
    Tag tag;
    Data *ty;                                               /* 타입 검사기가 기록하는 타입(typed AST). */
    union {
        long iv;                                            /* INT, BOOL */
        char *sv;                                           /* STR, SYM */
        struct { Data *car, *cdr; };                        /* DUO */
        struct { Data **items; int n, cap; };               /* VEC, SET */
        struct { char *fname; Data *sig, *params, *body, *env; Bop bop; };  /* FN, BOP */
        struct { char *cname; Data *parent, *fields, *methods; };           /* CLASS */
        struct { Data *cls, *slots; };                      /* OBJ */
    };
};

extern Data *Nil, *True, *False, *Void;

Data *mkint(long n);
Data *mkbool(int b);
Data *mkstr(char *s);
Data *mksym(char *s);
Data *mkduo(Data *a, Data *b);
Data *list3(Data *a, Data *b, Data *c);
Data *mkcoll(Tag tag);
void cpush(Data *c, Data *x);
int cfind(Data *c, Data *x);
void sadd(Data *s, Data *x);
Data *mkfn(char *name, Data *sig, Data *params, Data *body, Data *env);
Data *mkbop(char *name, Data *sig, Bop fn);
Data *mkclass(char *name, Data *parent);
int islist(Data *d);
int length(Data *l);
Data *append(Data *a, Data *b);
Data *assoc(Data *alist, char *name);
Data *mkenv(Data *up);
Data *envlook(Data *env, char *name);
void envdef(Data *env, Data *name, Data *v);
int iskeyword(char *s);
int equal(Data *a, Data *b);
Data *valtype(Data *v);
void prdata(Data *d, int raw);
void prtyped(Data *e);

#endif
