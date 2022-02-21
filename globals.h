#ifndef GLOBALS_H
#define GLOBALS_H

#define DBG 1
#define NFO 1

#include <stdlib.h>
#define dbg(...) do { if (DBG) printf(__VA_ARGS__); fflush(stdout); } while (0)
#define nfo(...) do { if (NFO) printf(__VA_ARGS__);                 } while (0)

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

// #ifdef DEBUG
//     #include <signal.h>
//     #define brk raise(TRAP);
// #endif

#define twopi     6.283185307179586
// #define pi        3.141592653589793 //fuck some other ass library defines it also
#define halfpi    1.5707963267948966
#define quarterpi 0.7853981633974483

/// fuck use it
// int _____thrallocs = 0;    //  NOLINT
// void* thralloc(size_t n) { // NOLINT
//     ++_____thrallocs;
//     return malloc(n);
// }

#endif
