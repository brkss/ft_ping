

# ifndef NETWORK_H
# define NETWORK_H

# include "ft_ping.h"

# define PING_DATALEN   56 
# define PING_PKTLEN    (sizeof(struct icmphdr) + PING_DATALEN) 

# define RCV_BUFLEN 1500

int         resolve_address(t_ping *ping);
int         create_socker();
void        build_packet(unsigned char *buf, uint16_t id, uint16_t seq);
uint16_t    checksum(void *data, int len);
int         receive_reply(t_ping *ping);
void        wait_replies(t_ping *ping, struct timespec *start);

# endif