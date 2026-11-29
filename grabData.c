#include <stdio.h>
//#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <assert.h>
#include "zlib.h"
#define CHUNK 65536

int readBuff(FILE *file, unsigned char buffer[], bool typeInt);
int findHeaders(FILE *file, unsigned char buffer[], unsigned int headers[]);

int zdecomp(int len, FILE *file);
int inf(int availIn, unsigned char in[], unsigned char out[], int* havePtr);

struct ihdr {
    int width;
    int height;
    int bitDepth;
    int colorType;
    unsigned char crc[4];
};
struct idat {
    int deflate;
    int zlib;
    unsigned char crc[4];
};

void main(int argc, char *argv[]) {
    unsigned char *buffer = calloc(CHUNK, 1);
    unsigned char *outBuff = calloc(CHUNK, 1);
    unsigned int *headers = calloc(100, sizeof(int));
    FILE *file = fopen(argv[1], "r");
    FILE *out;
    
    // Check for PNG Malformation
    fread(buffer, 8, 1, file);
    if (buffer[0] != 0x89 || buffer[1] != 0x50 || buffer[2] != 0x4E || buffer[3] != 0x47 || buffer[4] != 0x0D || buffer[5] != 0x0A || buffer[6] != 0x1A || buffer[7] != 0x0A) {
        printf("Png Malformed");
        return;
    }

    // When header is found, record its location in headers[]. headLen determines how many headers there are in total.
    int headLen = findHeaders(file, buffer, headers);

    struct ihdr img;
    struct idat imgData;

    // Get IHDR header info (headers[1]+4 should always be 16)
    fseek(file, headers[1]+4, 0);
    img.width = readBuff(file, buffer, true);
    img.height = readBuff(file, buffer, true);
    img.bitDepth = readBuff(file, buffer, false);
    img.colorType = readBuff(file, buffer, false);
    if (readBuff(file, buffer, false) != 0) { printf("Bad Compression method, Png Malformed"); }
    if (readBuff(file, buffer, false) != 0) { printf("Bad Filter method, Png Malformed"); }
    if (readBuff(file, buffer, false) != 0) { printf("Does not support interlacing, Png Malformed"); }
    
    fread(buffer, 4, 1, file);
    memcpy(&img.crc, &buffer, 4);
    // Add a CRC Check

    printf("Width: %d\nHeight: %d\nbitDepth: %d\ncolorType: %d\ncrc-start: %x\n", img.width, img.height, img.bitDepth, img.colorType, img.crc[0]);

    for(int i=1; i<headLen; i+=2) {
        if (headers[i-1] == 2) { //IDAT
            printf("IDAT, %d", headers[i]);
            fseek(file, headers[i]+4, 0);

            int len = headers[i+2]-headers[i]-4;

            unsigned long size = fread(buffer, 1, len, file);
            uLongf outBuffLen = CHUNK;

            uncompress(outBuff, &outBuffLen, buffer, size);

            printf(", fn - %d, len - %d\n", outBuff[0], len);
            remove("out.txt");
            out = fopen("out.txt", "wb");

            for(int h=0; h<img.height; h++) {
                int pxwidth = img.width*3+1;
                int sect = h*(pxwidth);
                int min;

                switch (outBuff[sect]) {
                    case 0:
                        fwrite(outBuff+sect, pxwidth, 1, out);
                        break;

                    case 1:
                        fwrite(outBuff+sect, 1, 1, out);
                        min = 3;

                        for(int i=1; i<(pxwidth); i++) {
                            if (i > min) {
                                outBuff[sect+i] += outBuff[sect+i-min];
                            }
                            fwrite(outBuff+sect+i, 1, 1, out);
                        }
                        break;

                    case 2:
                        fwrite(outBuff+sect, 1, 1, out);

                        for(int i=1; i<(pxwidth); i++) {
                            if (h > 0) {
                                outBuff[sect+i] += outBuff[sect+i-pxwidth];
                            }
                            fwrite(outBuff+sect+i, 1, 1, out);
                        }
                        break;
                        
                    case 3:
                        fwrite(outBuff+sect, 1, 1, out);
                        min = 3;

                        for(int i=1; i<(pxwidth); i++) {
                            int a = outBuff[sect+i-pxwidth];
                            int b = outBuff[sect+i-min];

                            if (h <= 0) { b = outBuff[sect+i-pxwidth]; }
                            if (i <= min) { a = outBuff[sect+i-min]; }

                            outBuff[sect+i] += floor((outBuff[sect+i-pxwidth] + outBuff[sect+i-min]) / 2);
                            fwrite(outBuff+sect+i, 1, 1, out);
                        }
                        break;

                    case 4:
                        fwrite(outBuff+sect, 1, 1, out);
                        min = 3;

                        for(int i=1; i<(pxwidth); i++) {
                            if (h > 0 && i > min) {
                                int a = outBuff[sect+i-pxwidth];
                                int b = outBuff[sect+i-min];
                                int c = outBuff[sect+i-min-pxwidth];

                                int p = a + b - c;
                                int pa = abs(p - a);
                                int pb = abs(p - b);
                                int pc = abs(p - c);
                                int Pr = 0;
                                if (pa <= pb && pa <= pc) {Pr = a;}
                                else if (pb <= pc) {Pr = b;}
                                else {Pr = c;}

                                outBuff[sect+i] += Pr;
                            }
                            fwrite(outBuff+sect+i, 1, 1, out);
                        }
                        break;
                }
            }

            fclose(out);
            // free(buffer);
            // free(outBuff);
            // unsigned char *buffer = calloc(CHUNK, 1);
            // unsigned char *outBuff = calloc(CHUNK, 1);
        }
        else if (headers[i-1] == 0) { //IHDR
            printf("IHDR, %d\n", headers[i]);
        }
        else if (headers[i-1] == 3) { //IEND
            printf("IEND, %d\n", headers[i]);
        }
        else if (headers[i-1] == 1) { //PLTE
            printf("PLTE, %d\n", headers[i]);
        }
    }

    fclose(file);
    return;
}

// Create integer from the buffer hex values
int readBuff(FILE *file, unsigned char buffer[], bool typeInt) {
    unsigned long int data = 0;

    if (typeInt == true) {
        fread(buffer, 4, 1, file);
        // printf("%02x%02x%02x%02x\n", buffer[0], buffer[1], buffer[2], buffer[3]);
        data = buffer[0] << 24 | buffer[1] << 16 | buffer[2] << 8 | buffer[3];

    } else {
        fread(buffer, 1, 1, file);
        data = buffer[0];
        //printf("%02x", buffer[0]);
    }

    return data;
}

// Even numbers == type, Odd numbers == byte
int findHeaders(FILE *file, unsigned char buffer[], unsigned int headers[]) {
    int byte = 0;
    int head = 0;
    bool found = false;
    
    fseek(file, 0, 0);
    while (true && fread(buffer, 1, 4, file) == 4) {
        if (buffer[0] == 0x49 && buffer[1] == 0x48 && buffer[2] == 0x44 && buffer[3] == 0x52) {
            //printf("FOUND IHDR AT %d\n", byte);
            headers[head] = 0;
            headers[head+1] = byte;
            head += 2;
        }  else if (buffer[0] == 0x50 && buffer[1] == 0x4C && buffer[2] == 0x54 && buffer[3] == 0x45) {
            //printf("FOUND PLTE AT %d\n", byte);
            headers[head] = 1;
            headers[head+1] = byte;
            head += 2;
        }else if (buffer[0] == 0x49 && buffer[1] == 0x44 && buffer[2] == 0x41 && buffer[3] == 0x54) {
            //printf("FOUND IDAT AT %d\n", byte);
            headers[head] = 2;
            headers[head+1] = byte;
            head += 2;
        } else if (buffer[0] == 0x49 && buffer[1] == 0x45 && buffer[2] == 0x4E && buffer[3] == 0x44) {
            //printf("FOUND IEND AT %d\n", byte);
            headers[head] = 3;
            headers[head+1] = byte;
            head += 2;
            return head;
        }
        byte++;
        fseek(file, byte, 0);
    }
    return head;
}