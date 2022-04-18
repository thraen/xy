#pragma once

#define MYMTU 508 // what do I know
/// https://stackoverflow.com/questions/1098897/what-is-the-largest-safe-udp-packet-size-on-the-internet
/// https://www.gamedeveloper.com/design/the-internet-sucks-or-what-i-learned-coding-x-wing-vs-tie-fighter

int sock_server();

int init_client_sock(int argc, char **argv);

#include <sys/types.h>
ssize_t cl_send( int sock, int buflen, char *buf );

typedef struct Universe Universe;
ssize_t cl_recv( int sock, int buflen, char *buf,
                 Universe *u );
                 
