#include <netinet/in.h>

#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>

#include <sys/epoll.h>
// https://gist.github.com/ishworgurung/2767784 // fuck make it perhaps so?

#include "globals.h"
#include "universe.h"

#define CTLPORT 2349
#define UDPPORT 9432

#define BUFLEN 256

typedef struct Client_Info {
    int id;
    struct sockaddr_in sother;
} Client_Info;

#define MAX_CLIENTS 10
int n_clients_ = 0;
Client_Info clients_[MAX_CLIENTS];

void parse_pkt(int n, char *buf) {
}

/// fuck hash
static
void register_if_unkown( struct sockaddr_in sother,
                         int *n_clients, Client_Info *clients )
{

    for (int i=0; i < *n_clients; ++i) {
        dbg("chck client %d of %d \n", i, n_clients_);
        if (    sother.sin_port == clients[i].sother.sin_port 
                && sother.sin_addr.s_addr == clients[i].sother.sin_addr.s_addr) 
        {
            dbg("known client\n");
            return;
        }
    }

    if(n_clients_ >= MAX_CLIENTS) {
        nfo("n_clients_ >= MAX_CLIENTS");
        return;
    }

    dbg("new client\n");
    clients_[n_clients_] = (Client_Info) {
        .id = n_clients_,
        .sother = sother
    };
    n_clients_++;
}

int server(void) {
    int sock;
    pexit_if ((sock=socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1);

    struct sockaddr_in sin;
    sin.sin_family = AF_INET;
    sin.sin_port = htons(UDPPORT);
    sin.sin_addr.s_addr = htonl(INADDR_ANY);
    memset(&sin.sin_zero, 0, sizeof(sin.sin_zero)); /// this must happen

    exit_if( bind(sock , (struct sockaddr*)&sin, sizeof(sin) ) == -1 );

    int epoll_fd;
    exit_if( (epoll_fd = epoll_create1(0)) < 0 );

    struct epoll_event in_event;

    in_event.events = EPOLLIN;
    in_event.data.fd = sock;

    dbg("add sock fd %d to epoll_fd for EPOLLIN\n", sock);
    exit_if( epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock, &in_event) );

#define MAX_EVENTS 10
    struct epoll_event events[MAX_EVENTS]; /// fuck malloc

    char buf[BUFLEN];
    struct sockaddr_in sother;
    socklen_t slen = sizeof(sother);

    while (1) {
        dbg("\nPolling epoll_fd ...\n");
        //fuck what is reasonable for max_events and timeout 
        int event_count = epoll_wait(epoll_fd, events, MAX_EVENTS, 10000); // fuck rate
        dbg("epoll_wait returned %d\n", event_count);

        for(int i = 0; i < event_count; i++) {
            dbg("%d ", i);
            /// fuck actually it must be EPOLLIN, because we only registered EPOLLIN
            if (events[i].events == EPOLLIN) {
                nfo("EPOLLIN, read from sock");
//                 ssize_t n = read(events[i].data.fd, buf, BUFLEN);

                int n = recvfrom(sock, buf, BUFLEN, 0,
                                 (struct sockaddr *) &sother, &slen);
                dbg("Received packet from %s:%d\n", inet_ntoa(sother.sin_addr),
                                                    ntohs(sother.sin_port));

                register_if_unkown(sother, &n_clients_, clients_);

                dbg("Received packet from %s:%d\n", inet_ntoa(sother.sin_addr), ntohs(sother.sin_port));

                nfo("%d bytes read.\n", n);
                nfo("Read '%s'\n", buf);
            }
        }

        /// send updates to all connected clients
        Client_Info *c = clients_;
        for (int i=0; i < n_clients_; i++, c++) {
            dbg("sendto %d", i);
            dbg(" %s:%d\n", inet_ntoa(c->sother.sin_addr), ntohs(c->sother.sin_port));
            char sbuf[6] = {'.', 'o', '_', 'O', '.', '\0'};
            int ret = sendto(sock, sbuf, sizeof(sbuf), 0,
                             (struct sockaddr *) &c->sother, sizeof(c->sother));
            if (ret < 0) 
                perr_exit("poopy\n");
        }
    }

    close(sock);
}

#include <netdb.h>
void client(int argc, char **argv) {

    int sock;
    pexit_if( (sock=socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1 );

    struct sockaddr_in sother;
    sother.sin_family = AF_INET;
    sother.sin_port = htons(UDPPORT);
    sother.sin_addr.s_addr = htonl(INADDR_ANY);
    memset(&sother.sin_zero, 0, sizeof(sother.sin_zero)); /// this must happen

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

    bzero((char *) &sother, sizeof(sother));
    sother.sin_family = AF_INET;
    sother.sin_port = htons(UDPPORT);
    bcopy( (char *)  server_entry->h_addr, 
           (char *) &sother.sin_addr.s_addr,
            server_entry->h_length);

    if ( connect(sock, (struct sockaddr *) &sother, sizeof(sother)) < 0 ) 
        perr_exit("ERROR connecting");

    char buf[BUFLEN];
    while (1) {
        bzero(buf, BUFLEN);
        buf[0] = 'a';
        buf[1] = 'b';
        buf[2] = '\0';
        buf[3] = '\0';
        ssize_t ret;
        exit_if( ( ret = write(sock, buf, BUFLEN) ) < 0 );

        bzero(buf, BUFLEN);
        exit_if( ( ret =  read(sock, buf, BUFLEN) ) < 0 );
//         ret = recv(sock, buf, BUFLEN, 0);

        exit_if( BUFLEN < ret); /// fuck

        dbg("read %zd bytes from server %*s\n",  ret, (int) ret, buf);

        usleep(1000000); /// fuck rate
    }

    close(sock);
}

int main(int argc, char **argv) {
    if (argc > 1)
        client(argc, argv);
    else
        server();
}


