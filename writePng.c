#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <assert.h>
#include "zlib.h"
#define CHUNK 65536

void writePng(unsigned char *infile, char *outfile, unsigned long  *width, unsigned long  *height) {
    unsigned char *buffer = calloc(100, 1);
    FILE *file = fopen(outfile, "wb");
    pngmeta img;

    // write IHDR
    unsigned int ihdrchunk[] = {sendian(0x89504E47), sendian(0x0D0A1A0A), sendian(13)};
    fwrite(ihdrchunk, 1, sizeof(ihdrchunk), file);
    
    img.width = sendian(width[0]);
    img.height = sendian(height[0]);
    unsigned char ihdrchunkcrc[] = {0x49, 0x48, 0x44, 0x52, img.width, img.width>>8, img.width>>16, img.width>>24, img.height, img.height>>8, img.height>>16, img.height>>24, 0x08, 0x02, 0x00, 0x00, 0x00};
    fwrite(ihdrchunkcrc, 1, sizeof(ihdrchunkcrc), file);
    unsigned char *crcstore = calloc(8, 1);
    unsigned long int crcint = sendian(crc(ihdrchunkcrc, (int)sizeof(ihdrchunkcrc)));
    memcpy(crcstore, &crcint, 8);
    fwrite(crcstore, 4, 1, file);

    // write IDAT
    unsigned int idatchunk[] = {sendian(width[0]*height[0]+8), sendian(0x49444154)};
    fwrite(idatchunk, sizeof idatchunk, 1, file);



    fclose(file);
    return;
}