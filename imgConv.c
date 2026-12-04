#include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <stdbool.h>
// #include <stdint.h>
// #include <math.h>
#include "decodePng.c"
#include "writeBmp.c"

/*
./imgConv <inFile> <outFile> -s / --specify <new file extension>
*/

void main(int argc, char *argv[]) {
    unsigned long int *width = calloc(8, 1);
    unsigned long int *height = calloc(8, 1);

    unsigned char *buffer = decodePng(argv[1], width, height);
    writeBmp(buffer, argv[2], width, height);

    free(width);
    free(height);
}