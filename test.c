#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    unsigned char buffer[50];// = {0x49, 0x44, 0x41, 0x54};
    
    FILE *file = fopen(argv[1], "r");

    while(fread(buffer, 1, 1, file) == 1) {
        printf("%02x:", buffer[0]);
    }
    printf("\n");

    // printf("%d\n", 0x49444154);
    // printf("%d", buffer[0] << 12 | buffer[1] << 8 | buffer[2] << 4 | buffer[3]);
}