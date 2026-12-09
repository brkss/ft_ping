

# ifndef NETWORK_H
# define NETWORK_H

# include "ft_ping.h"

# define PING_DATALEN   56 
# define PING_PKTLEN    (sizeof(struct icmphdr) + PING_DATALEN) 

int         resolve_address(t_ping *ping);
int         create_socker();
void        build_packet(unsigned char *buf, uint16_t id, uint16_t seq);
uint16_t    checksum(void *data, int len);

# endif