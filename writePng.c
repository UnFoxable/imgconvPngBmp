#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <assert.h>
#include "zlib.h"
#define CHUNK 65536

int paeth(int a, int b, int c);

void writePng(unsigned char *infile, char *outfile, unsigned long  *width, unsigned long  *height) {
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

    pngscanline scanl;
    unsigned char *buffer = malloc((width[0]*3+1)*height[0]);
    scanl.scanlineroot = calloc(width[0]*3+1, 1);
    scanl.scanline0 = calloc(width[0]*3+1, 1);
    scanl.scanline1 = malloc(width[0]*3+1);
    scanl.scanline2 = malloc(width[0]*3+1);
    scanl.scanline3 = malloc(width[0]*3+1);
    scanl.scanline4 = malloc(width[0]*3+1);

    // printbuff(infile, width, height);
    for(int h=0; h<height[0]; h++) {
        memcpy(scanl.scanlineroot, infile+(h*(width[0]*3+1)), width[0]*3+1);
        memcpy(scanl.scanline1, scanl.scanlineroot, width[0]*3+1);
        memcpy(scanl.scanline2, scanl.scanlineroot, width[0]*3+1);
        memcpy(scanl.scanline3, scanl.scanlineroot, width[0]*3+1);
        memcpy(scanl.scanline4, scanl.scanlineroot, width[0]*3+1);
        scanl.filter0 = scanl.filter1 = scanl.filter2 = scanl.filter3 = scanl.filter4 = 0;

        // Apply all filter bits, and store total result in scanl.filter1, scanl.filter2, etc;
        // Use the filter bit with the best result
        for(int w=width[0]*3; w>0; w--) {
            scanl.scanline1[w] -= scanl.scanline1[w-3];
            scanl.scanline2[w] -= scanl.scanline0[w];
            scanl.scanline3[w] -= floor((scanl.scanline1[w-3] + scanl.scanline0[w]) / 2);
            scanl.scanline4[w] -= paeth(scanl.scanline1[w-3], scanl.scanline0[w], scanl.scanline0[w-3]);
        }

        // Use scanline0 as the memory for previous line seen there is no need to modify it
        memcpy(scanl.scanline0, scanl.scanlineroot, width[0]*3+1);
        for(int w=1; w<width[0]*3+1; w++) {
            scanl.filter0 += scanl.scanline0[w];
            scanl.filter1 += scanl.scanline1[w];
            scanl.filter2 += scanl.scanline2[w];
            scanl.filter3 += scanl.scanline3[w];
            scanl.filter4 += scanl.scanline4[w];
        }
        // for(int w=0; w<width[0]*3+1; w++) {
        //     printf("%02x", scanl.scanline1[w]);
        // }
        // printf("\n");
        // for(int w=0; w<width[0]*3+1; w++) {
        //     printf("%02x", scanl.scanline2[w]);
        // }
        // printf("\n");
        // for(int w=0; w<width[0]*3+1; w++) {
        //     printf("%02x", scanl.scanline3[w]);
        // }
        // printf("\n");
        // for(int w=0; w<width[0]*3+1; w++) {
        //     printf("%02x", scanl.buffer[w]);
        // }
        // printf("\n");
        // printf("\nFilter Sum\n%d, %d, %d, %d, %d\n", scanl.filter0, scanl.filter1, scanl.filter2, scanl.filter3, scanl.filter4);
        scanl.minfilter = (unsigned long int)fmin((double)scanl.filter0, fmin((double)scanl.filter1, fmin((double)scanl.filter2, fmin((double)scanl.filter3, (double)scanl.filter4))));
        
        if(scanl.minfilter == scanl.filter0) {
            memcpy(buffer+h*(width[0]*3+1), scanl.scanline0, width[0]*3+1);
            scanl.filterbit = 0x00;
            memcpy(buffer+h*(width[0]*3+1), &scanl.filterbit, 1);

        } else if (scanl.minfilter == scanl.filter1) {
            memcpy(buffer+h*(width[0]*3+1), scanl.scanline1, width[0]*3+1);
            scanl.filterbit = 0x01;
            memcpy(buffer+h*(width[0]*3+1), &scanl.filterbit, 1);

        } else if (scanl.minfilter == scanl.filter2) {
            memcpy(buffer+h*(width[0]*3+1), scanl.scanline2, width[0]*3+1);
            scanl.filterbit = 0x02;
            memcpy(buffer+h*(width[0]*3+1), &scanl.filterbit, 1);

        } else if (scanl.minfilter == scanl.filter3) {
            memcpy(buffer+h*(width[0]*3+1), scanl.scanline3, width[0]*3+1);
            scanl.filterbit = 0x03;
            memcpy(buffer+h*(width[0]*3+1), &scanl.filterbit, 1);

        } else if (scanl.minfilter == scanl.filter4) {
            memcpy(buffer+h*(width[0]*3+1), scanl.scanline4, width[0]*3+1);
            scanl.filterbit = 0x04;
            memcpy(buffer+h*(width[0]*3+1), &scanl.filterbit, 1);
        }

        // for(int w=0; w<width[0]*3+1; w++) {
        //     printf("%02x", buffer[w]);
        // }
        // printf("\n");
    }
    free(scanl.scanline1);
    free(scanl.scanline2);
    free(scanl.scanline3);
    free(scanl.scanline4);
    free(scanl.scanline0);

    //https://zlib.net/manual.html#Utility
    uLong srclen = (width[0]*3+1)*height[0];
    uLongf destlen = (width[0]*3+1)*height[0]*3;
    unsigned char *compressed = malloc(destlen);
    compress(compressed, &destlen, buffer, srclen);
    
    // write IDAT length & header
    unsigned int idatchunk[] = {sendian(destlen), sendian(0x49444154)};
    fwrite(idatchunk, sizeof idatchunk, 1, file);
    fwrite(compressed, 1, destlen, file);


    unsigned char *idatcrcbuf = malloc(destlen+4);
    unsigned char idattype[] = {0x49, 0x44, 0x41, 0x54};
    memcpy(idatcrcbuf, idattype, 4);
    memcpy(idatcrcbuf+4, compressed, destlen);
    crcint = sendian(crc(idatcrcbuf, (int)(destlen+4)));
    memcpy(crcstore, &crcint, 8);
    fwrite(crcstore, 4, 1, file);
    free(idatcrcbuf);

    unsigned int iendchunk[] = {sendian(0), sendian(0x49454E44)};
    fwrite(iendchunk, sizeof iendchunk, 1, file);
    unsigned char iendcrcdata[] = {0x49, 0x45, 0x4E, 0x44};
    crcint = sendian(crc(iendcrcdata, (int)sizeof(iendcrcdata)));
    memcpy(crcstore, &crcint, 8);
    fwrite(crcstore, 4, 1, file);

    fclose(file);
    return;
}

int paeth(int a, int b, int c) {
    int p = a + b - c;
    int pa = abs(p - a);
    int pb = abs(p - b);
    int pc = abs(p - c);

    if(pa <= pb && pa <= pc) return a;
    if(pb <= pc) return b;
    return c;
}