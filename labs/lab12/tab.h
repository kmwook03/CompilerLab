#ifndef __TAB_H__
#define __TAB_H__

#include "data.h"

Data *mktab(Data *up);
Data *tabget(Data *env, Data *name);
Data *tabset(Data *env, Data *name, Data *value);

#endif
