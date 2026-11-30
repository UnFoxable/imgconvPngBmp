#include <stdio.h>
//#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

#include <assert.h>
#include "zlib.h"
#define CHUNK 65536

int readBuff(FILE *file, unsigned char buffer[], bool typeInt);
int findHeaders(FILE *file, unsigned char buffer[], unsigned int headers[]);

void make_crc_table(void);
unsigned long update_crc(unsigned long crc, unsigned char *buf, int len);
unsigned long crc(unsigned char *buf, int len);

struct ihdr {
    int width;
    int height;
    int bitDepth;
    int colorType;
    int crc;
};

void main(int argc, char *argv[]) {
    unsigned char *buffer = calloc(CHUNK, 1);
    unsigned int *headers = calloc(CHUNK, sizeof(int));
    FILE *file = fopen(argv[1], "rb");
    FILE *out;
    
    // Check for PNG Malformation
    fread(buffer, 8, 1, file);
    if (buffer[0] != 0x89 || buffer[1] != 0x50 || buffer[2] != 0x4E || buffer[3] != 0x47 || buffer[4] != 0x0D || buffer[5] != 0x0A || buffer[6] != 0x1A || buffer[7] != 0x0A) {
        printf("Png Malformed");
        return;
    }

    // Find image Metadata
    findHeaders(file, buffer, headers);
    struct ihdr img;

    // Get IHDR header info (headers[1]+4 should always be 16)
    fseek(file, headers[1]+4, 0);
    img.width = readBuff(file, buffer, true);
    img.height = readBuff(file, buffer, true);
    img.bitDepth = readBuff(file, buffer, false);
    img.colorType = readBuff(file, buffer, false);
    if (readBuff(file, buffer, false) != 0) { printf("Bad Compression method, Png Malformed"); return; }
    if (readBuff(file, buffer, false) != 0) { printf("Bad Filter method, Png Malformed"); return; }
    if (readBuff(file, buffer, false) != 0) { printf("Does not support interlacing, Png Malformed"); return; }
    img.crc = readBuff(file, buffer, true);

    // CRC Check
    fseek(file, headers[1], 0);
    fread(buffer, 17, 1, file);
    if((int)crc(buffer, 17) != img.crc) { printf("CRC Failed\n"); return; }

    printf("Width: %d\nHeight: %d\nbitDepth: %d\ncolorType: %d\n", img.width, img.height, img.bitDepth, img.colorType);

    int z=1;
    while(headers[z-1] != 2) { z+=2; }
    unsigned long first = headers[z];

    printf("IDAT - %d", first);
    fseek(file, first-4, 0);

    unsigned long read, inLen, len = 0;
    unsigned long totalLen = (img.width*3+1)*img.height;
    unsigned char headerName[4];
    unsigned char *inBuff = realloc(buffer, totalLen);
    unsigned char *merge = calloc(1, 1);
    int crcStore[2];

    // DO NOT TOUCH!!!
    // Parse through IDAT for length, identifier, data, crc
    do {
        fseek(file, first-4+read, 0);
        len = readBuff(file, merge, true);

        merge = realloc(merge, len+4);
        // Read CRC into first 4 bytes of merge, then ignore those bytes until crc calculation (with merge+4)
        fread(merge, 1, 4, file);

        fread(merge+4, 1, len, file);
        memcpy(inBuff+inLen, merge+4, len);
        inLen += len;
        read += len+12;
        // CRC
        crcStore[0] = crc(merge, len+4);
        crcStore[1] = readBuff(file, merge+4, true);
        if(crcStore[0] != crcStore[1]) { printf("\nCRC Failed\n%x, %x", crcStore[0], crcStore[1]); return; }

        fseek(file, 4, SEEK_CUR);
        fread(headerName, 1, 4, file);
    } while(headerName[0] != 0x49 || headerName[1] != 0x45 || headerName[2] != 0x4E || headerName[3] != 0x44);
    
    uLongf outBuffLen = totalLen;
    unsigned char *outBuff = calloc(totalLen, 1);
    bool f = uncompress(outBuff, &outBuffLen, inBuff, read);
    free(inBuff);
    free(merge);
    free(headers);
    fclose(file);

    printf(", fn - %d, len - %d\n", outBuff[0], len);
    printf("%s uncompress\n", f?"failed":"succeeded");
    remove("out.txt");
    out = fopen("out.txt", "wb");

    for(int h=0; h<img.height; h++) {
        int pxwidth = img.width*3+1;
        int sect = h*(pxwidth);
        int min;

        switch (outBuff[sect]) {
            case 0:
                fwrite(outBuff+sect+1, pxwidth-1, 1, out);
                break;

            case 1:
                // fwrite(outBuff+sect, 1, 1, out);
                min = 3;

                for(int i=1; i<(pxwidth); i++) {
                    if (i > min) {
                        outBuff[sect+i] += outBuff[sect+i-min];
                    }
                    fwrite(outBuff+sect+i, 1, 1, out);
                }
                break;

            case 2:
                // fwrite(outBuff+sect, 1, 1, out);

                for(int i=1; i<(pxwidth); i++) {
                    if (h > 0) {
                        outBuff[sect+i] += outBuff[sect+i-pxwidth];
                    }
                    fwrite(outBuff+sect+i, 1, 1, out);
                }
                break;
                
            case 3:
                // fwrite(outBuff+sect, 1, 1, out);
                min = 3;

                for(int i=1; i<(pxwidth); i++) {
                    int a = 0;
                    int b = 0;

                    if (h > 0) { a = outBuff[sect+i-pxwidth]; }
                    if (i > min) { b = outBuff[sect+i-min]; }

                    outBuff[sect+i] += floor((a + b) / 2);
                    fwrite(outBuff+sect+i, 1, 1, out);
                }
                break;

            case 4:
                // fwrite(outBuff+sect, 1, 1, out);
                min = 3;

                for(int i=1; i<(pxwidth); i++) {
                    int a = 0;
                    int b = 0;
                    int c = 0;

                    if (h > 0) { a = outBuff[sect+i-pxwidth]; }
                    if (i > min) { b = outBuff[sect+i-min]; }
                    if (h > 0 && i > min) { c = outBuff[sect+i-min-pxwidth]; }

                    int p = a + b - c;
                    int pa = abs(p - a);
                    int pb = abs(p - b);
                    int pc = abs(p - c);
                    int Pr = 0;
                    if (pa <= pb && pa <= pc) {Pr = a;}
                    else if (pb <= pc) {Pr = b;}
                    else {Pr = c;}

                    outBuff[sect+i] += Pr;
                    fwrite(outBuff+sect+i, 1, 1, out);
                }
                break;
        }
    }

    fclose(out);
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
            return head;
        } else if (buffer[0] == 0x49 && buffer[1] == 0x45 && buffer[2] == 0x4E && buffer[3] == 0x44) {
            //printf("FOUND IEND AT %d\n", byte);
            headers[head] = 3;
            headers[head+1] = byte;
            head++;
            return head;
        }
        byte++;
        fseek(file, byte, 0);
    }
    return head;
}

/* CRC calc from w3.org */

/* Table of CRCs of all 8-bit messages. */
unsigned long crc_table[256];

/* Flag: has the table been computed? Initially false. */
int crc_table_computed = 0;

/* Make the table for a fast CRC. */
void make_crc_table(void)
{
  unsigned long c;
  int n, k;

  for (n = 0; n < 256; n++) {
    c = (unsigned long) n;
    for (k = 0; k < 8; k++) {
      if (c & 1)
        c = 0xedb88320L ^ (c >> 1);
      else
        c = c >> 1;
    }
    crc_table[n] = c;
  }
  crc_table_computed = 1;
}
/* Update a running CRC with the bytes buf[0..len-1]--the CRC
   should be initialized to all 1's, and the transmitted value
   is the 1's complement of the final running CRC (see the
   crc() routine below). */

unsigned long update_crc(unsigned long crc, unsigned char *buf, int len)
{
  unsigned long c = crc;
  int n;

  if (!crc_table_computed)
    make_crc_table();
  for (n = 0; n < len; n++) {
    c = crc_table[(c ^ buf[n]) & 0xff] ^ (c >> 8);
  }
  return c;
}

/* Return the CRC of the bytes buf[0..len-1]. */
unsigned long crc(unsigned char *buf, int len)
{
  return update_crc(0xffffffffL, buf, len) ^ 0xffffffffL;
}