#ifndef FT_PING_H
# define FT_PING_H

# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <string.h>
# include <netdb.h>          /* getaddrinfo, freeaddrinfo, gai_strerror */
# include <arpa/inet.h>      /* inet_ntop */
# include <netinet/in.h>     /* struct sockaddr_in */
# include <sys/socket.h>   /* socket */
# include <errno.h>
#include <netinet/ip_icmp.h>   /* struct icmphdr, ICMP_ECHO */
#include <sys/time.h>          /* gettimeofday */
#include <netinet/ip_icmp.h>   /* struct icmphdr, ICMP_ECHO */
#include <arpa/inet.h>         /* htons */
#include <signal.h>
#include <time.h>            /* clock_gettime */
#include <math.h>

typedef struct  s_opts {
    int         verbose;
    char        *host;
} t_opts;

typedef struct s_ping {
    t_opts          op;
    struct          sockaddr_in     dest;
    char            ip[INET_ADDRSTRLEN];
    int             socket_fd;
    uint16_t        id;
    uint16_t        seq;

    unsigned int    sent;
    unsigned int    received;

    double          rtt_min;
    double          rtt_max;
    double          rtt_sum;
    double          rtt_sumsq;      
} t_ping;

extern volatile sig_atomic_t    keepRunning;

#endif