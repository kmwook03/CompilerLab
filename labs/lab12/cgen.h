#ifndef __CGEN_H__
#define __CGEN_H__

#include "data.h"

int code_gen(Data *pgm, Data *tab);
int code_l(Data *var, Data *tab);
int code_r(Data *exp, Data *tab);

#endif
