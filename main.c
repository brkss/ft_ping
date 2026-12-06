
#include "ft_ping.h"

int main(int argc, char **argv) {


    // check arg count 
    if (argc <= 1){
        printf("ft_ping: missing host operand\n");
        printf("try 'ft_ping -?' for more informations\n");
        exit(64);
    }

    printf("arg count : %d\n", argc);



    for (int i = 0; i < argc; i++){
        printf(">> %s\n", argv[i]);
    }

    printf("hello world \n"); 

    return 0;
}