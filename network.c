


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
        fprintf(stderr, "ft_ping: unknown host\n");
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
   int              fd;
   struct timeval   tv;

   tv.tv_sec = 1;
   tv.tv_usec = 0;

    fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    
    if (fd < 0) {
        if (errno == EPERM || errno == EACCES)
            fprintf(stderr, "ft_ping: socket create failed : need sudo permission!\n");
        else 
            fprintf(stderr, "ft_ping: create socket failed %s\n", strerror(errno));
        return (-1);
    }
    // set socket timeout 
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0){
        fprintf(stderr, "ft_ping: setsockopt failed %s\n", strerror(errno));
        close(fd);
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



void                    print_ip_dump(struct iphdr *ip, struct icmphdr *icmp){

    unsigned char      *bytes;
    size_t              i;

    (void)icmp;
    char                src[INET_ADDRSTRLEN];
    char                dst[INET_ADDRSTRLEN];
    uint16_t            frag;


    bytes = (unsigned char *)ip;
    printf("IP Hdr Dump:\n");
    i = 0;

    printf(" ");
    while (i < sizeof(struct iphdr)){
        printf("%02x", bytes[i]);
        if (i % 2 == 1)
            printf(" ");
        i++;
    }

    printf("\n");

    printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src\tDst\tData\n");

    inet_ntop(AF_INET, &ip->saddr, src, sizeof(src));
    inet_ntop(AF_INET, &ip->daddr, dst, sizeof(dst));
    frag = ntohs(ip->frag_off);

    printf(" %1x  %1x  %02x %04x %04x   %1x %04x  %02x  %02x %04x %s  %s \n",
        ip->version, ip->ihl, ip->tos, ntohs(ip->tot_len), ntohs(ip->id),
        (frag >> 13) & 0x7, frag & 0x1FFF, ip->ttl, ip->protocol,
        ntohs(ip->check), src, dst);

    printf("ICMP: type %u, code %u, size %d, id 0x%04x, seq 0x%04x\n",
        icmp->type, icmp->code, ntohs(ip->tot_len) - ip->ihl * 4,
        ntohs(icmp->un.echo.id), ntohs(icmp->un.echo.sequence));
}


static const char*       icmp_error_message(uint8_t type, uint8_t code) {
    
    if (type == ICMP_TIME_EXCEEDED && code == 0)
        return ("Time to live exceeded");
    if (type == ICMP_DEST_UNREACH && code == 1) 
        return ("Destination Host Unreachable");
    
    return ("Unknown Error");
}


// handle one incoming packet : 1 echo reply, 2 icmp error, 0 nothing for us, -1 failure
int                     receive_reply(t_ping *ping){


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



    fromlen = sizeof(from);
    n = recvfrom(ping->socket_fd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
    gettimeofday(&now, NULL);

    if (n < 0){
        if (errno == EAGAIN || errno == EWOULDBLOCK) // 
            return (0);
        if (errno == EINTR) // ctr + c
            return (0);
        printf("ft_ping : failed to recieve packet\n");
        return (-1);
    }

    ip = (struct iphdr *)buf; // ip header
    iplen = ip->ihl * 4; // ihl count 4 byte units 
    if (n < iplen + (ssize_t)sizeof(struct icmphdr))
        return (0); // too short to be valid !
    icmp = (struct icmphdr *)(buf + iplen); // icmp start after header 

    // ttl check ! 
    if (icmp->type == ICMP_TIME_EXCEEDED || icmp->type == ICMP_DEST_UNREACH){
        struct iphdr    *inner_ip = (struct iphdr *)(icmp + 1);
        struct icmphdr  *inner_icmp = (struct icmphdr *) ((unsigned char *)inner_ip + inner_ip->ihl * 4);

        if((unsigned char *)(inner_icmp + 1) > buf + n) {
            return (0);
        }
        if (ntohs(inner_icmp->un.echo.id) != ping->id) {
            return (0);
        }
        inet_ntop(AF_INET, &from.sin_addr, from_ip, sizeof(from_ip));
        printf("%zd bytes from %s: %s\n", n - iplen, from_ip, icmp_error_message(icmp->type, icmp->code));
        if (ping->op.verbose)
            print_ip_dump(inner_ip, inner_icmp);
        return (2);
    }

    if (icmp->type != ICMP_ECHOREPLY) // check bounced back packets 
        return (0);
    if (ntohs(icmp->un.echo.id) != ping->id) // not our ft_ping !
        return (0);
    
    if (n < iplen + (ssize_t)(sizeof(struct icmphdr) + sizeof(sent)))
        return (0);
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
    ping->received++;
    return(1);
}


// read replies until 1 second has passed since start
void                    wait_replies(t_ping *ping, struct timespec *start){

    struct timespec     now;
    struct timeval      tv;
    long                left;

    while (keepRunning) {
        clock_gettime(CLOCK_MONOTONIC, &now);
        left = 1000000 - (now.tv_sec - start->tv_sec) * 1000000
            - (now.tv_nsec - start->tv_nsec) / 1000;
        if (left <= 0)
            return ;

        tv.tv_sec = left / 1000000;
        tv.tv_usec = left % 1000000;
        if (setsockopt(ping->socket_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0
            || receive_reply(ping) < 0) {
            usleep(left); // keep the 1 second rhythm, do not retry in a loop
            return ;
        }
    }
}
