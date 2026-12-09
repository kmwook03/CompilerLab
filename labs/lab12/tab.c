#include "env.h"
#include "tab.h"

Data *mktab(Data *up)
{
    return mkenv(up);
}

Data *tabget(Data *env, Data *name)
{
    return envget(env, name);
}

Data *tabset(Data *env, Data *name, Data *value)
{
    return envset(env, name, value);
}
