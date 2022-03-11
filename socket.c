// #include <sys/types.h>
#include <netinet/in.h>
// #include <fcntl.h>


// #include <string.h>
// #include <stdio.h>
// #include <stdlib.h>
#include <unistd.h>

// #include <sys/socket.h>
// #include <arpa/inet.h>

#include "globals.h"
#include "universe.h"

// #include <sys/epoll.h>

#define CTLPORT 2349
#define UDPPORT 9432

#define BUFLEN 256

int dings(void)
{
    struct sockaddr_in sin, si_other;

    int s;
    size_t slen = sizeof(si_other);
    int recv_len;

    char buf[BUFLEN];

    ///create udp socket
    pexit_if ((s=socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1);

    sin.sin_family = AF_INET;
    sin.sin_port = htons(CTLPORT);
    sin.sin_addr.s_addr = htonl(INADDR_ANY);
    memset(&sin.sin_zero, 0, sizeof(sin.sin_zero)); /// this must happen

    //bind socket to port
    exit_if( bind(s , (struct sockaddr*)&sin, sizeof(sin) ) == -1 );

    //keep listening for data
    while(1)
    {
        dbg("Waiting for data...");
        fflush(stdout);

        //try to receive some data, this is a blocking call
        exit_if( (recv_len = recvfrom(s, buf, BUFLEN, 0, (struct sockaddr *) &si_other, &slen)) == -1 );

        //print details of the client/peer and the data received
        dbg("Received packet from %s:%d\n", inet_ntoa(si_other.sin_addr), ntohs(si_other.sin_port));
        dbg("Data: %s\n" , buf);

        //now reply the client with the same data
        exit_if( sendto(s, buf, recv_len, 0, (struct sockaddr*) &si_other, slen) == -1 );
    }

    close(s);
    return 0;
}

int sock_server() {
    char buffer[BUFLEN];
    struct sockaddr_in sin, cli_addr;
    int n;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) 
        perr_exit("ERROR opening socket");

    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = INADDR_ANY;
    sin.sin_port = htons(CTLPORT);
    memset(&sin.sin_zero, 0, sizeof(sin.sin_zero)); /// this must happen

    if (bind(sockfd, (struct sockaddr *) &sin, sizeof(sin)) < 0) 
        perr_exit("ERROR on binding");

    listen(sockfd,5);
    int clilen = sizeof(cli_addr);
    int newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);
    if (newsockfd < 0) 
        perr_exit("ERROR on accept");

    while (1) { // fuck synchronize
        bzero(buffer,BUFLEN);
        n = read(newsockfd,buffer,255);
        if (n < 0) perr_exit("ERROR reading from socket");

        dbg("Here is the message: %s\n",buffer);
        n = write(newsockfd,"I got your message",18);
        if (n < 0) perr_exit("ERROR writing to socket");
    }

    return 0; 
}

/// fuck no need
#include <netdb.h> 

int sock_client(int argc, char **argv) {
    int sockfd, portno, n;

    struct sockaddr_in sin;
    struct hostent *server;

    char buffer[BUFLEN];
    if (argc < 3) {
       fprintf(stderr,"usage %s hostname port\n", argv[0]);
       exit(0);
    }
    portno = atoi(argv[2]);
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) 
        perr_exit("ERROR opening socket");
    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }

    bzero((char *) &sin, sizeof(sin));
    sin.sin_family = AF_INET;
    bcopy((char *)server->h_addr, 
         (char *)&sin.sin_addr.s_addr,
         server->h_length);
    sin.sin_port = htons(portno);
    if (connect(sockfd,(struct sockaddr *)&sin,sizeof(sin)) < 0) 
        perr_exit("ERROR connecting");
    dbg("Please enter the message: ");
    bzero(buffer,BUFLEN);
    fgets(buffer,255,stdin);
    n = write(sockfd,buffer,strlen(buffer));
    if (n < 0) 
         perr_exit("ERROR writing to socket");
    bzero(buffer,BUFLEN);
    n = read(sockfd,buffer,255);
    if (n < 0) 
         perr_exit("ERROR reading from socket");
    dbg("%s\n",buffer);
    return 0;
}
