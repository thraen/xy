#ifndef LOGGING_H
#define LOGGING_H

#define DBG 1
#define NFO 1

#include <stdlib.h>
#define dbg(...) do { if (DBG) printf(__VA_ARGS__); fflush(stdout); } while (0)
#define nfo(...) do { if (NFO)   printf(__VA_ARGS__);                 } while (0)

#include <stdio.h>
#define err_exit(...) do {fprintf(stderr, __VA_ARGS__); exit(1); } while (0)

#define exit_if(...)    if (__VA_ARGS__)  err_exit(#__VA_ARGS__)
#define exit_ifnot(...) if (!__VA_ARGS__) err_exit(!#__VA_ARGS__)

#endif
