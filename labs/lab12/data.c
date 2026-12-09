#include <stdlib.h>
#include <string.h>
#include "data.h"

Data *mknat(Nat n)
{
    Data *data = malloc(sizeof(Data));
    data->tag = TNAT;
    data->nv = n;
    return data;
}

Data *mksym(Str s)
{
    Data *data = malloc(sizeof(Data));
    data->tag = TSYM;
    data->sv = strdup(s);
    return data;
}

Data *mknil()
{
    Data *data = malloc(sizeof(Data));
    data->tag = TNIL;
    return data;
}

Data *mkduo(Data *a, Data *b)
{
    Pair *pair = malloc(sizeof(Pair));
    pair->d[0] = a;
    pair->d[1] = b;

    Data *data = malloc(sizeof(Data));
    data->tag = TDUO;
    data->pv = pair;
    return data;
}

Data *fst(Data *duo)
{
    return duo->pv->d[0];
}

Data *snd(Data *duo)
{
    return duo->pv->d[1];
}

Data **psnd(Data *duo)
{
    return &(duo->pv->d[1]);
}

int isnil(Data *d)
{
    if (d->tag == TNIL) {
        return 1;
    } else {
        return 0;
    }
}

int isduo(Data *d)
{
    if (d->tag == TDUO) {
        return 1;
    } else {
        return 0;
    }
}

int issymbol(Data *d)
{
    if (d->tag == TSYM) {
        return 1;
    } else {
        return 0;
    }
}

