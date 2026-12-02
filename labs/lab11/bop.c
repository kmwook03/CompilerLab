#include "data.h"
#include "env.h"
#include "bop.h"

Data *bop_car(Data *as) 
{
    return fst(fst(as));
}

Data *bop_cdr(Data *as) 
{
    return snd(fst(as));
}

Data *bop_cons(Data *as) 
{
    return mkduo(fst(as), fst(snd(as)));
}

Data *bop_add(Data *as) 
{
    return mknat(fst(as)->nv + fst(snd(as))->nv);
}

Data *bop_mul(Data *as) 
{
    return mknat(fst(as)->nv * fst(snd(as))->nv);
}
