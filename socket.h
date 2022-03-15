#pragma once

#ifdef __cplusplus
extern "C" {
#endif

int sock_server();

int init_client_sock(int argc, char **argv);

#include <sys/types.h>
ssize_t cl_send( int sock, int buflen, char *buf );

typedef struct Universe Universe;
ssize_t cl_recv( int sock, int buflen, char *buf,
                 Universe *u );
                 

#ifdef __cplusplus
}
#endif
