
#include "ft_ping.h"
#include "network.h"


volatile sig_atomic_t  keepRunning = 1;

void handleSigInt(int sig) {
    (void)sig;
    keepRunning = 0;
}


void print_try(){
    printf("try 'ft_ping -?' for more informations\n");
}

void print_help() {
    printf("Options valid for all request types: \n\n");
    printf("-v, --verbose              verbose output \n");
}

int parse_args(int argc, char **argv, t_opts *op){
    int     opt;
    opterr  = 0;


    while(1) {
        optopt = 0;
        opt = getopt(argc, argv, "v?");
        if  (opt == -1)
            break;
        if (opt == 'v'){
            op->verbose = 1;
        }
        else if (opt == '?' && optopt == 0){
            print_help();
            exit(0);
        }else {
            printf("ft_ping: invalid option -- '%c'\n", optopt);
            print_try();
        }
    }
    if (optind >= argc) {
        printf("ft_ping: missing host operand\n");
        print_try();
        exit(64);
    }

    op->host = argv[optind];

    return 0;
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
        printf("ft_ping: create socket faield \n");
        exit(fd);
    }

    ping.socket_fd = fd;
    
    // ping loop !
    
    unsigned char packet[PING_PKTLEN];

    printf("ft_ping %s (%s): 56 data bytes", ping.op.host, ping.ip);
    if (ping.op.verbose)
        printf(", id 0x%04x = %u", ping.id, ping.id);
    printf("\n");

    ssize_t sent = 0;
    while(keepRunning) {
        build_packet(packet, ping.id, ping.seq);
        sent = sendto(ping.socket_fd, packet, PING_PKTLEN, 0, (struct sockaddr *)&ping.dest, sizeof(ping.dest));
        if (sent < 0) {
            printf("ft_ping: failed to send packet !\n");
            exit(1);
        }else if (sent != PING_PKTLEN)
            printf("ft_ping: packet sent partially!\n");
        
        if (sent == PING_PKTLEN)
            ping.sent++;
        
        if (receive_reply(&ping) == 1)
            ping.received++;
        
        ping.seq++;
        sleep(1);
    }

    close(fd);

    unsigned int loss = 0;
    if (ping.sent > 0) 
        loss = (ping.sent - ping.received) * 100 / ping.sent;
 
    printf("--- %s ft_ping statistics ---\n", ping.op.host);
    printf("%u packets transmitted, %u packets received, %u%% packet loss \n", ping.sent, ping.received, loss);
    
    double avg;
    double stddev;

    if (ping.received > 0){
        avg = ping.rtt_sum / ping.received;
        stddev = sqrt(ping.rtt_sumsq / ping.received - avg * avg);
        printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n", ping.rtt_min, avg, ping.rtt_max, stddev);
    }
    printf("verbose=%d host=%s\n", op.verbose, op.host);
    return 0;
   
}