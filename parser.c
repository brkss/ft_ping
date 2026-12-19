

#include "parser.h"


void        print_try(){

    printf("try 'ft_ping -?' for more informations\n");
}

void        print_help() {

    printf("Usage: ft_ping [-v] [-h] [-?] host\n");
    printf("Send ICMP ECHO_REQUEST packets to a network host (needs root rights).\n\n");
    printf("  host                       IPv4 address or hostname\n");
    printf("  -v                         verbose output\n");
    printf("  -h, -?                     give this help list\n");
}



int         parse_args(int argc, char **argv, t_opts *op){
    
    int     opt;
    opterr  = 0;


    while(1) {
        optopt = 0;
        opt = getopt(argc, argv, "vh?");
        if  (opt == -1)
            break;
        if (opt == 'v'){
            op->verbose = 1;
        }
        else if (opt == 'h' || (opt == '?' && optopt == 0)){
            print_help();
            exit(0);
        }else {
            printf("ft_ping: invalid option -- '%c'\n", optopt);
            print_try();
            exit(64);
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