#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    unsigned char buffer[50] = {89 50 4E 47 0D 0A 1A 0A 00 00 00 0D 49 48 44 52
00 00 00 01 00 00 00 01 08 02 00 00 00 90 77 53
DE 00 00 00 0C 49 44 41 54 08 D7 63 F8 CF C0 00
00 03 01 01 00 18 DD 8D B0 00 00 00 00 49 45 4E
44 AE 42 60 82};
    
    FILE *file = fopen(argv[1], "r");
    
    // for (int h=1; h<atoi(argv[2]); h++) {
    //     for (int w=0; w<atoi(argv[3])*3; w++) {
    //         fread(buffer, 1, 1, file);
    //         printf("%02x", buffer[0]);
    //     }
    //     printf("\n");
    // }
    while(fread(buffer, 1, 1, file) == 1) {
        printf("%02x", buffer[0]);
    }

    // printf("%c", buffer[0]);

    printf("\n");
}