


#include "network.h"



int     resolve_address(t_ping *ping){
    struct      addrinfo    hints;
    struct      addrinfo    *res;
    char        ip[INET_ADDRSTRLEN];
    int         err;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_RAW;
    hints.ai_protocol = IPPROTO_ICMP;

    printf("resolving [%s]\n", ping->op.host);

    err = getaddrinfo(ping->op.host, NULL, &hints, &res);
    if (err != 0){
        printf("error : %s\n", gai_strerror(err));
        return (1);
    }

    memcpy(&ping->dest, res->ai_addr, sizeof(ping->dest));
    freeaddrinfo(res);

    inet_ntop(AF_INET, &ping->dest.sin_addr, ip, sizeof(ip));
    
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


void    build_packet(unsigned char *buf, uint16_t id, uint16_t seq) {
    struct      icmphdr     *icmp;
    struct      timeval     now;
    size_t                  i;

    memset(buf, 0, PING_PKTLEN); // should be changed with PING_PKTLEN
    icmp = (struct icmphdr *)buf;
    icmp->type = ICMP_ECHO;
    icmp->code = 0;
    icmp->un.echo.id = htons(id);
    icmp->un.echo.sequence = htons(seq);

    gettimeofday(&now, NULL);
    memcpy(buf + sizeof(struct icmphdr), &now, sizeof(now));
 
    i = sizeof(struct icmphdr) + sizeof(now);
    while (i < PING_PKTLEN) {
        buf[i] = (unsigned char)i;
        i++;
    }

    icmp->checksum = 0;
    icmp->checksum = checksum(buf, PING_PKTLEN);
}


uint16_t    checksum(void *data, int len) {
    uint16_t    *ptr;
    uint32_t    sum;

    ptr = data;
    sum = 0;


    while (len > 1){
        sum += *ptr;
        ptr++;
        len -= 2;
    }

    if (len == 1)
        sum += *(uint8_t *)ptr;
    while (sum >> 16) 
        sum = (sum & 0xFFFF) + (sum >> 16);

    return ((uint16_t)~sum);
}

// void    ping_loop(t_ping *ping){



//     while (1){

//     }
// }