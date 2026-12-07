
#include "ft_ping.h"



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

    t_opts      op     = {0};
    int         res     = 0; 

    res = parse_args(argc, argv, &op);
    if (res)
        return (res);

    printf("verbose=%d host=%s\n", op.verbose, op.host);
    return 0;
   
}