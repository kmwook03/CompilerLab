#ifndef EVAL_H
#define EVAL_H

#include "data.h"

extern Data *Env;

void init(void);
Data *eval(Data *e, Data *env);

#endif
