#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

void writeBmp(unsigned char *infile, char *outfile, unsigned long  *width, unsigned long  *height) {
    FILE *file = fopen(outfile, "wb");
    pngmeta img;
}