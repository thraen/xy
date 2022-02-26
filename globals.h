#ifndef GLOBALS_H
#define GLOBALS_H

#define DBG 1
#define NFO 1
#define ERR 1

#include <stdlib.h>
#define err(...) do { if (ERR) fprintf(stderr, __VA_ARGS__);                 } while (0)
#define dbg(...) do { if (DBG)  printf(        __VA_ARGS__); fflush(stdout); } while (0)
#define nfo(...) do { if (NFO)  printf(        __VA_ARGS__);                 } while (0)

#include <stdio.h>
#define err_exit(...) do {fprintf(stderr, __VA_ARGS__); exit(1); } while (0)

#define exit_if(...)    if (__VA_ARGS__)  err_exit("FATAL " #__VA_ARGS__)
#define exit_ifnot(...) if (!__VA_ARGS__) err_exit("FATAL " !#__VA_ARGS__)

// only works on x86 but less hassle than signal TRAP
#define brk asm("int $3");

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))
// #define membsize(type, member) sizeof(((type *)0)->member)

#ifdef DEBUG
    #include <assert.h>
    #define _assert(...) assert(__VA_ARGS__)
#else
    #define _assert(...) 
#endif

#define twopi     6.283185307179586
#ifndef pi
#define pi        3.141592653589793
#endif
#define halfpi    1.5707963267948966
#define quarterpi 0.7853981633974483

#endif
