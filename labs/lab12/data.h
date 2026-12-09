#ifndef __DATA_H__
#define __DATA_H__
typedef enum { TNAT, TCHR, TSTR, TSYM, TNIL, TDUO, TBOP } Tag;
typedef unsigned int Nat;
typedef char Chr;
typedef char *Str;
typedef struct _Pair *Duo;
typedef struct _Data *(*Bop) (struct _Data *as);
typedef struct _Data {
    Tag tag;
    union {
        Nat nv;
        Chr cv;
        Duo pv;
        Str sv;
        Bop fv;
    };
} Data;
typedef struct _Pair {
    Data *d[2];
} Pair;

Data *mknat(Nat n);
Data *mksym(Str s);
Data *mknil();
Data *mkduo(Data *a, Data *b);

Data *fst(Data *duo);
Data *snd(Data *duo);
Data **psnd(Data *duo);

int isnil(Data *);
int isduo(Data *);
int issymbol(Data *);

#endif
