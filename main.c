
#include "ft_ping.h"
#include "network.h"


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
            printf("verbosing ....\n");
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
    int resolved = resolve_address(&ping.op);
    if (resolved != 0) {
        exit(1);
    }

    // socket creation 
    int fd = create_socker();
    if (fd < 0) {
        printf("create socker faield \n");
        exit(fd);
    }

    ping.socket_fd = fd;
    
    // ping loop !
    
    unsigned char packet[PING_PKTLEN];

    build_packet(packet, ping.id, ping.seq);

    debug_packet(packet, PING_PKTLEN);

    close(fd);
    printf("verbose=%d host=%s\n", op.verbose, op.host);
    return 0;
   
}