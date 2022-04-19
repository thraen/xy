#pragma once

typedef struct Universe Universe; /// fuck does fwd declare even make sense in c?
typedef struct Control Control;

int sock_server(Universe *u);

int init_client_sock(int argc, char **argv);

#include <sys/types.h>

ssize_t cl_send( int sock, const Control *);
ssize_t cl_recv( int sock, Universe *);
                 
