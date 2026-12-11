#ifndef MAIN_H
#define MAIN_H

#include "data.h"

#define ERR  "error: "
#define TERR "type error: "
void fail(const char *kind, const char *fmt, ...) __attribute__((noreturn));
#define rterr(...) fail(ERR, __VA_ARGS__)
#define tyerr(...) fail(TERR, __VA_ARGS__)
void run(Data *e);

#endif
