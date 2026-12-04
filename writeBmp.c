#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
// #include <stdbool.h>

struct meta {
    int size;
    int offset;
    int DibLen;
    int width;
    int height;
    int pxBits;
    int bitCompression;
    int bitSizeImage;
    int bitClrUsed;
    int bitClrImportant;
};

void writeBmp(unsigned char *infile, char *outfile, unsigned long  *width, unsigned long  *height) {
    FILE *file = fopen(outfile, "wb");
    struct meta meta;
    
    // DIB header
    meta.DibLen = 40;
    // Width && Height expressed in pixels
    meta.width = width[0];
    meta.height = height[0];
    meta.pxBits = 24;
    meta.bitCompression = 0;
    meta.bitSizeImage = ceil(meta.width*3.0/4.0)*4*meta.height; // bitmap image size
    meta.bitClrUsed = 0;
    meta.bitClrImportant = 0;
    unsigned int dibHead[] = {meta.DibLen, meta.width, meta.height, 0x0001 | meta.pxBits << 16, meta.bitCompression, meta.bitSizeImage, 0, 0, meta.bitClrUsed, meta.bitClrImportant};

    // File header
    meta.offset = 54; // where the bmp data starts
    meta.size = meta.offset+meta.bitSizeImage; // size of the entire file
    unsigned char fileHead[] = {0x42, 0x4d, meta.size, meta.size >> 8, meta.size >> 16, meta.size >> 24, 0x00, 0x00, 0x00, 0x00, meta.offset, meta.offset >> 8, meta.offset >> 16, meta.offset >> 24};
    
    fwrite(fileHead, 1, sizeof(fileHead), file);
    fwrite(dibHead, 1, sizeof(dibHead), file);

    // Pixel Array
    // 1 row of bytes must divisble by 4, pixels be damned
    int pad = meta.width % 4;
    int hold = 0, loc = 0;
    unsigned char *buffer = calloc(meta.bitSizeImage+pad*meta.width, 1);

    for (int i=meta.height-1; i>=0; i--) {
        // Note: Add +1 to (meta.width*3) at infile+(meta.width*3+1) due to decodePng including the filter bit in buffer (before it didn't write filter bit to file)
        memcpy(buffer+(meta.width*3*i+(pad*i)), infile+(meta.width*3+1)*(meta.height-1-i), meta.width*3);

        // Go to &buffer, go forward the previous line (width*3pixels*height + padding*height) then go to next padding section (width*3pixels)
        memcpy(buffer+meta.width*3*i+(pad*i)+meta.width*3, &pad, pad);
        // printf("tmp - %d, height - %d\n", meta.width*3+meta.width*3*i+(pad*i), i);
        
        for(int w=0; w<(meta.width*3); w+=3) {
            loc = meta.width*3*i+w+pad*i;
            // printf(" width - %d, loc - %d\n", w, loc);
            
            // Hold first hex
            hold = buffer[loc+1];
            // Set first hex to third hex
            buffer[loc+1] = buffer[loc+2];
            // Set third hex to first hex
            buffer[loc+2] = hold;
        }
    }
    fwrite(buffer, 1, meta.bitSizeImage, file);

    // fclose(infile);
    fclose(file);
    free(buffer);
    return;
}