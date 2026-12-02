#ifndef __BOP_H__
#define __BOP_H__

#include "data.h"

Data *bop_car(Data *as);
Data *bop_cdr(Data *as);
Data *bop_cons(Data *as);
Data *bop_add(Data *as);
Data *bop_mul(Data *as);

#endif
