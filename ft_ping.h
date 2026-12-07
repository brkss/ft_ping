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

typedef struct  s_opts {
    int         verbose;
    char        *host;
} t_opts;

typedef struct s_ping {
    t_opts          op;
    struct          sockaddr_in     dest;
    char            ip[INET_ADDRSTRLEN];
    int             socket_fd;
} t_ping;

#endif