


#include "network.h"



int     resolve_address(t_ping *ping){
    struct      addrinfo    hints;
    struct      addrinfo    *res;
    struct      sockaddr_in addr;
    char        ip[INET_ADDRSTRLEN];
    int         err;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_RAW;
    hints.ai_protocol = IPPROTO_ICMP;

    err = getaddrinfo(ping->op.host, NULL, &hints, &res);
    if (err != 0){
        printf("error : %s\n", gai_strerror(err));
        return (1);
    }

    memcpy(&addr, res->ai_addr, sizeof(addr));
    freeaddrinfo(res);

    inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));
    
    printf("%s -> (%s)\n", ping->op.host, ip);
    
    
    return (0);
}


// create socket , return a socket file descriptor or -1 in case creation failed
int     create_socker(){
   int      fd;

    fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (fd < 0) {
        if (errno == EPERM || errno == EACCES)
            printf("ft_ping: socket create failed : need sudo permission!\n");
        else 
            printf("ft_ping: create socket failed %s\n", strerror(errno));
        return (-1);
    }

    return (fd);
}