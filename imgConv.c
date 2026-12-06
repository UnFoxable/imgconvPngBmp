#include "structs.c"
#include "helpers.c"
#include "decodePng.c"
#include "writeBmp.c"
#include "writePdf.c"
#include "decodeBmp.c"
// #include "extractPdf.c"
#include "writePng.c"
#include <stdio.h>
#include <stdlib.h>
#include <regex.h>

/* ./imgConv <inFile> <outFile> */

void main(int argc, char *argv[]) {
    unsigned long int *width = calloc(8, 1);
    unsigned long int *height = calloc(8, 1);
    unsigned char *buffer;
    regmatch_t offset[1];

    // read buffer
    // printf("-----------\n");
    // for(int h=1; h<=height[0]; h++) {
    //     for(int w=1; w<width[0]*3+1; w++) {
    //         printf("%02x", (buffer+w*h)[0]);
    //     } 
    //     printf("\n");
    // }

    if(regmatch(argv[1], "^.*.png$", 0, offset) == 0) {
        buffer = decodePng(argv[1], width, height);

        if(regmatch(argv[2], "^.*.bmp$", 0, offset) == 0) {
            writeBmp(buffer, argv[2], width, height);

        } else if(regmatch(argv[2], "^.*.pdf$", 0, offset) == 0){
            writePdf(buffer, argv[2], width, height);
        } else { printf("could not match file extension\n"); exit(1); }
    } else if(regmatch(argv[1], "^.*.bmp$", 0, offset) == 0) {
        buffer = decodeBmp(argv[1], width, height);

        if(regmatch(argv[2], "^.*.png$", 0, offset) == 0) {
            writePng(buffer, argv[2], width, height);
        } else if(regmatch(argv[2], "^.*.pdf$", 0, offset) == 0) {
            writePdf(buffer, argv[2], width, height);
        } else { printf("could not match file extension\n"); exit(1); }
    } else { printf("could not match file extension\n"); exit(1); }
    // // Maybe read the start of the file and detect what bits it uses in else part

    free(width);
    free(height);
    exit(0);
}