#ifndef CHECK_H
#define CHECK_H

#include "data.h"

extern Data *TEnv, *Classes;

char *tname(Data *t);
int compat(Data *t, Data *u);
Data *findclass(char *name);
Data *findmethod(Data *cls, char *name);
void target(Data *t, Data **name, Data **type);
Data *fnsig(Data *params, Data *ret, Data **names);
Data *applysig(char *name, Data *sig, Data *types, const char *kind);
void newcheck(Data *cls, Data *types, const char *kind);
void tbind(Data *env, Data *name, Data *t, int fixed);
Data *check(Data *e, Data *env);

#endif
