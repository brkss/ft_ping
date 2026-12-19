
#include "ft_ping.h"
#include "network.h"
#include "parser.h"


volatile sig_atomic_t  keepRunning = 1;

void handleSigInt(int sig) {
    (void)sig;
    keepRunning = 0;
}





int main(int argc, char **argv) {

    signal(SIGINT, handleSigInt);

    t_ping      ping   = {0};
    t_opts      op     = {0};

    ping.op     = op;
    ping.id     = getpid() & 0xFFFF;
    ping.seq    = 0;
    
    int         res     = 0; 

    // parse flags and host
    res = parse_args(argc, argv, &ping.op);
    if (res)
        return (res);
    
    // resolve host IP 
    int resolved = resolve_address(&ping);
    if (resolved != 0) {
        exit(1);
    }

    // socket creation 
    int fd = create_socker();
    if (fd < 0) {
        exit(1); // create_socker already printed the error
    }

    ping.socket_fd = fd;
    
    // ping loop !
    
    unsigned char packet[PING_PKTLEN];

    printf("PING %s (%s): 56 data bytes", ping.op.host, ping.ip);
    if (ping.op.verbose)
        printf(", id 0x%04x = %u", ping.id, ping.id);
    printf("\n");

    ssize_t sent = 0;
    struct timespec start;
    while(keepRunning) {
        clock_gettime(CLOCK_MONOTONIC, &start);
        build_packet(packet, ping.id, ping.seq);
        sent = sendto(ping.socket_fd, packet, PING_PKTLEN, 0, (struct sockaddr *)&ping.dest, sizeof(ping.dest));
        if (sent < 0) {
            printf("ft_ping: failed to send packet !\n");
            exit(1);
        }else if (sent != PING_PKTLEN)
            printf("ft_ping: packet sent partially!\n");
        
        if (sent == PING_PKTLEN)
            ping.sent++;
        
        // read every reply until 1 second has passed since the send
        wait_replies(&ping, &start);
        
        ping.seq++;
    }

    close(fd);

    unsigned int loss = 0;
    if (ping.sent > ping.received) // duplicates can make received bigger than sent
        loss = (ping.sent - ping.received) * 100 / ping.sent;
 
    printf("--- %s ping statistics ---\n", ping.op.host);
    printf("%u packets transmitted, %u packets received, %u%% packet loss\n", ping.sent, ping.received, loss);
    
    double avg;
    double variance;

    if (ping.received > 0){
        avg = ping.rtt_sum / ping.received;
        variance = ping.rtt_sumsq / ping.received - avg * avg;
        if (variance < 0) // rounding can go slightly below 0, sqrt would give nan
            variance = 0;
        printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n", ping.rtt_min, avg, ping.rtt_max, sqrt(variance));
    }
   
    return 0;
   
}