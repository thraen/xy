#include <netinet/in.h>

#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>

#include <sys/epoll.h>
// https://gist.github.com/ishworgurung/2767784 // fuck make it perhaps so?

#include "socket.h"
#include "globals.h"
#include "time.h"
#include "universe.h"

#define CTLPORT 2349
#define UDPPORT 9432

typedef struct Client_Info {
    int id;
    struct sockaddr_in sother;
    float last_seen;
} Client_Info;

#define MAX_CLIENTS 10
/// fuck put into a server state
static int n_clients_ = 0;
static Client_Info clients_[MAX_CLIENTS];

#define MYMTU 508 // what do I know
/// https://stackoverflow.com/questions/1098897/what-is-the-largest-safe-udp-packet-size-on-the-internet
/// https://www.gamedeveloper.com/design/the-internet-sucks-or-what-i-learned-coding-x-wing-vs-tie-fighter

static
void pack_universe( const Universe *u,
                    char *buf )
{
    dbg("pack_universe() %d things, sizeof(Thing) %lu, total: %lu",  u->n_things, sizeof(Thing), u->n_things* sizeof(Thing));
    exit_if( sizeof(int) + u->n_things * sizeof(Thing) > MYMTU ); /// fuck for now

    /// fuck we can copy the whole struct
    int *bla = (int *) buf;
    *bla = u->n_things;
    buf += sizeof(u->n_things);
    memcpy(buf, &(u->things), u->n_things*sizeof(Thing));
}

static
void unpack_universe( const char *buf,
                      Universe *u )
{
    dbg("unpack_universe\n");

    int *n_things = &( u->n_things );
    Thing *tp  = u->things;

    /// fuck we can copy the whole struct
    *n_things = *( (int *) buf );
    dbg("%d", *n_things);
    buf += sizeof(*n_things);
    memcpy(tp, buf, *n_things * sizeof(Thing));
}

/// fuck hash
static
int register_and_stamp( struct sockaddr_in sother,
                        int *n_clients, Client_Info *clients )
{
    for (int i=0; i < *n_clients; ++i) {
        dbg("chck client %d of %d \n", i, n_clients_);
        if ( sother.sin_port == clients[i].sother.sin_port 
             && sother.sin_addr.s_addr == clients[i].sother.sin_addr.s_addr )
        {
            dbg("known client\n");
            clients[i].last_seen = now();
            return i;
        }
    }

    if( *n_clients >= MAX_CLIENTS ) {
        nfo("n_clients_ >= MAX_CLIENTS");
        return -1;
    }

    dbg("new client\n");
    clients_[n_clients_] = (Client_Info) {
        .id = *n_clients,
        .sother = sother,
        .last_seen = now()
    };
    (*n_clients)++;
    return *n_clients;
}

static
int init_server_sock(void) {
    int sock;
    pexit_if ((sock=socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1);

    struct sockaddr_in sin;
    sin.sin_family = AF_INET;
    sin.sin_port = htons(UDPPORT);
    sin.sin_addr.s_addr = htonl(INADDR_ANY);
    memset(&sin.sin_zero, 0, sizeof(sin.sin_zero)); /// this must happen

    exit_if( bind(sock , (struct sockaddr*)&sin, sizeof(sin) ) == -1 );
    return sock;
}

int sock_server(Universe *u) {
    int sock = init_server_sock();

    int epoll_fd;
    exit_if( (epoll_fd = epoll_create1(0)) < 0 );

    struct epoll_event in_event;

    in_event.events = EPOLLIN;
    in_event.data.fd = sock;

    dbg("add sock fd %d to epoll_fd for EPOLLIN\n", sock);
    exit_if( epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock, &in_event) );

#define MAX_EVENTS 10
    struct epoll_event events[MAX_EVENTS]; /// fuck malloc

    char buf[MYMTU];
    struct sockaddr_in sother;
    socklen_t slen = sizeof(sother);

    while (1) {
        dbg("\nPolling epoll_fd ...\n");
        //fuck what is reasonable for max_events and timeout 
        int event_count = epoll_wait(epoll_fd, events, MAX_EVENTS, 100); // fuck rate?
        dbg("epoll_wait returned %d\n", event_count);

        for(int i = 0; i < event_count; i++) {
            dbg("%d ", i);
            /// fuck actually it must be EPOLLIN, because we only registered EPOLLIN
            if (events[i].events == EPOLLIN) {
                dbg("EPOLLIN, read from sock\n");
//                 ssize_t n = read(events[i].data.fd, buf, MYMTU);

                int n = recvfrom(sock, buf, MYMTU, 0,
                                 (struct sockaddr *) &sother, &slen);

                Control ctl;
                memcpy(&ctl, buf, sizeof(Control));
                apply_control(ctl, u); /// fuck, this doesn't feel right here, but perhaps it's just a feeling

                dbg("Received packet from %s:%d\n", inet_ntoa(sother.sin_addr),
                                                    ntohs(sother.sin_port));

                nfo("%d bytes read: %.*s\n", n, n, buf);
                register_and_stamp(sother, &n_clients_, clients_);
            }
        }

        /// send updates to all connected clients
        Client_Info *c = clients_;
        for (int i=0; i < n_clients_; i++, c++) {
            dbg("sendto %d", i);
            dbg(" %s:%d\n", inet_ntoa(c->sother.sin_addr), ntohs(c->sother.sin_port));
            char sbuf[MYMTU]; // fuck no need, we have the buf
            pack_universe(u, sbuf);

            int ret = sendto(sock, sbuf, sizeof(sbuf), 0,
                             (struct sockaddr *) &c->sother, sizeof(c->sother));
            if (ret < 0) 
                perr_exit("poopy\n");

            if (now() - clients_[i].last_seen > 1.0) {
                nfo("Timeout %d", i);
                if (i != n_clients_-1)
                    clients_[i] = clients_[n_clients_-1];
                n_clients_--;
            }
        }
    }

    close(sock);
}

#include <netdb.h>
int init_client_sock(int argc, char **argv)
{
    int sock;
    pexit_if( (sock=socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1 );

    if (argc < 2) {
        fprintf(stderr,"usage %s hostname port\n", argv[0]);
        exit(0);
    }

    struct hostent *server_entry;
    server_entry = gethostbyname(argv[1]); // fuck free
    if (server_entry == NULL) {
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }

    struct sockaddr_in sother;
    sother.sin_family = AF_INET;
    sother.sin_port = htons(UDPPORT);
    memset(&sother.sin_zero, 0, sizeof(sother.sin_zero)); /// this must happen
    bcopy( (char *)  server_entry->h_addr, 
           (char *) &sother.sin_addr.s_addr,
            server_entry->h_length);

    if ( connect(sock, (struct sockaddr *) &sother, sizeof(sother)) < 0 ) 
        perr_exit("ERROR connecting");

    return sock;
}

// void pack_control( int thing_id, 
//                    vec3 force,
//                    vec3 torque,
//                    char *buf )
// {
// }

// void unpack_control( int thing_id, 
//                      vec3 force,
//                      vec3 torque,
//                      char *buf )
// {
// }

ssize_t cl_send(int sock, const Control *control)
{
    char buf[MYMTU];
    exit_if(sizeof(Control) > MYMTU); /// fuck assert

    //     bzero(buf, MYMTU); /// fuck actually no need
    memcpy(buf, control, sizeof(Control));

    ssize_t ret;
    exit_if( ( ret = write(sock, buf, MYMTU) ) < 0 );
    return ret;
}

ssize_t cl_recv( int sock, Universe *u )
{
    char buf[MYMTU];
    exit_if(sizeof(Control) > MYMTU);

    bzero(buf, MYMTU);
    ssize_t ret;
    exit_if( ( ret =  read(sock, buf, MYMTU) ) < 0 );

    unpack_universe(buf, u);
    return ret;
}

void client(int argc, char **argv, Universe *u) {
    int sock = init_client_sock(argc, argv);

    char buf[MYMTU];
    while (1) {
        ssize_t ret; 

        Control control;
        ret = cl_send(sock, &control);

        exit_if( MYMTU < ret); /// fuck is that even possible

        dbg("read %zd bytes from server %.*s\n",  ret, (int) ret, buf);

//         int n_things; Thing *tings;

        ret = cl_recv(sock, u);

        dbg("parsed universe n=%d | %f %f %f", u->n_things, 
                u->things[0].x[0], 
                u->things[0].x[1], 
                u->things[0].x[2] 
        );

        usleep(1000000); /// fuck rate
    }

    close(sock);
}

// int main(int argc, char **argv) {
//     if (argc > 1) {
//         Universe u; 
//         client(argc, argv, &u);
//     }
//     else {
//         Universe u; 
//         init_universe(&u);
//         evolve(&u);
//         sock_server(&u);
//     }
// }


