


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

    err = getaddrinfo(ping->op.host, NULL, &hints, &res);
    if (err != 0){
        printf("error : %s\n", gai_strerror(err));
        return (1);
    }

    memcpy(&ping->dest, res->ai_addr, sizeof(ping->dest));
    freeaddrinfo(res);

    inet_ntop(AF_INET, &ping->dest.sin_addr, ip, sizeof(ip));

    memcpy(&ping->ip, ip, sizeof(ping->ip));
    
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


int         receive_reply(t_ping *ping){


    unsigned char       buf[RCV_BUFLEN];
    struct sockaddr_in  from;
    socklen_t           fromlen;
    ssize_t             n;
    struct iphdr        *ip;
    struct icmphdr      *icmp;
    int                 iplen;
    char                from_ip[INET_ADDRSTRLEN];

    struct timeval      now;
    struct timeval      sent;
    double              rtt;



    while (1) {
        fromlen = sizeof(from);
        n = recvfrom(ping->socket_fd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
        gettimeofday(&now, NULL);

        if (n < 0){
            if (errno == EAGAIN || errno == EWOULDBLOCK) // 
                return (0);
            if (errno == EINTR) // ctr + c
                return (0);
            perror("ft_ping : failed to recieve packet\n");
            return (-1);
        }

        ip = (struct iphdr *)buf; // ip header
        iplen = ip->ihl * 4; // ihl count 4 byte units 
        if (n < iplen + (ssize_t)sizeof(struct icmphdr))
            continue; // too short to be valid !
        icmp = (struct icmphdr *)(buf + iplen); // icmp start after header 
        if (ntohs(icmp->un.echo.id) != ping->id) // not our ft_ping !
            continue;
        
        inet_ntop(AF_INET, &from.sin_addr, from_ip, sizeof(from_ip));

        memcpy(&sent, buf + iplen + sizeof(struct icmphdr), sizeof(sent));
        rtt = (now.tv_sec - sent.tv_sec) * 1000.0 + (now.tv_usec - sent.tv_usec) / 1000.0;

        // stats !
        if (ping->received == 0 || rtt < ping->rtt_min)
            ping->rtt_min = rtt;
        if (rtt > ping->rtt_max)
            ping->rtt_max = rtt;

        ping->rtt_sum += rtt;
        ping->rtt_sumsq += rtt * rtt;

        printf("%zd bytes from %s: icmp_seq=%u ttl=%u time=%.3f ms\n",
            n - iplen,
            from_ip,
            ntohs(icmp->un.echo.sequence),
            ip->ttl,
            rtt
        );
        return(1);
    }
}