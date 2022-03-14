
int sock_server();

int sock_client(int argc, char **argv);

#include <sys/types.h>
ssize_t cl_send( int sock, int buflen, char *buf );

struct Ting;
ssize_t cl_recv( int sock, int buflen, char *buf,
                 int *n_tings, Ting **tings );
