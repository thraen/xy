#ifndef GLOBALS_H
#define GLOBALS_H


// only works on x86 but less hassle than signal TRAP
#define brk asm("int $3");

#define arrlen(arr) (sizeof(arr) / sizeof(arr[0]))

// #ifdef DEBUG
//     #include <signal.h>
//     #define brk raise(TRAP);
// #endif

#endif
