#include <stdio.h>
//#include <stdint.h>
//#include <stdlib.h>
#include <string.h>

#include <assert.h>
#include "zlib.h"
#define CHUNK 16384

int readBuff(FILE *file, unsigned char buffer[], bool typeInt);
int findHeaders(FILE *file, unsigned char buffer[], unsigned char headers[]);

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
    unsigned char buffer[64];
    //unsigned char outBuff[65536];
    unsigned char headers[100];
    FILE *file = fopen(argv[1], "r");
    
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
            printf("IDAT\n");
            fseek(file, headers[i]+4, 0);

            int len = headers[i+2]-headers[i]-8;

            zdecomp(len, file);
            printf("%d\n", headers[i]);

            fclose(file);
            return;
        }
        else if (headers[i-1] == 0) { //IHDR
            printf("IHDR\n");
        }
        else if (headers[i-1] == 3) { //IEND
            printf("IEND\n");
        }
        else if (headers[i-1] == 1) { //PLTE
            printf("PLTE\n");
        }
    }

    fclose(file);
    return;
}

// Create integer from the buffer hex values
int readBuff(FILE *file, unsigned char buffer[], bool typeInt) {
    int data = 0;

    if (typeInt == true) {
        fread(buffer, 4, 1, file);
        //printf("%02x%02x%02x%02x", buffer[0], buffer[1], buffer[2], buffer[3]);
        data = buffer[0] << 12 | buffer[1] << 8 | buffer[2] << 4 | buffer[3];

    } else {
        fread(buffer, 1, 1, file);
        data = buffer[0];
        //printf("%02x", buffer[0]);
    }

    //printf("\n");
    return data;
}

// Even numbers == type, Odd numbers == byte
int findHeaders(FILE *file, unsigned char buffer[], unsigned char headers[]) {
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

int inf(int availIn, unsigned char in[], unsigned char out[], int* havePtr) {
    int ret;
    z_stream strm;

    /* allocate inflate state */
    strm.zalloc = Z_NULL;
    strm.zfree = Z_NULL;
    strm.opaque = Z_NULL;
    strm.avail_in = 0;
    strm.next_in = Z_NULL;
    ret = inflateInit(&strm);
    if (ret != Z_OK)
        return ret;

    /* decompress until deflate stream ends or end of file */
    do {
        strm.avail_in = availIn;
        // if (ferror(source)) {
        //     (void)inflateEnd(&strm);
        //     return Z_ERRNO;
        // }
        if (strm.avail_in == 0)
            break;
        strm.next_in = in;

        /* run inflate() on input until output buffer not full */
        do {
            strm.avail_out = CHUNK;
            strm.next_out = out;
            ret = inflate(&strm, Z_NO_FLUSH);
            assert(ret != Z_STREAM_ERROR);  /* state not clobbered */
            switch (ret) {
            case Z_NEED_DICT:
                ret = Z_DATA_ERROR;     /* and fall through */
            case Z_DATA_ERROR:
            case Z_MEM_ERROR:
                (void)inflateEnd(&strm);
                return ret;
            }
            *havePtr = CHUNK - strm.avail_out;
            // fwrite(out, 1, have, dest);
            // if (fwrite(out, 1, have, dest) != have || ferror(dest)) {//
            //     (void)inflateEnd(&strm);
            //     return Z_ERRNO;
            // }
        } while (strm.avail_out == 0);

        /* done when inflate() says it's done */
    } while (ret != Z_STREAM_END);

    /* clean up and return */
    (void)inflateEnd(&strm);
    return ret == Z_STREAM_END ? Z_OK : Z_DATA_ERROR;
}

/* report a zlib or i/o error */
void zerr(int ret)
{
    fputs("zpipe: ", stderr);
    switch (ret) {
    case Z_ERRNO:
        if (ferror(stdin))
            fputs("error reading stdin\n", stderr);
        if (ferror(stdout))
            fputs("error writing stdout\n", stderr);
        break;
    case Z_STREAM_ERROR:
        fputs("invalid compression level\n", stderr);
        break;
    case Z_DATA_ERROR:
        fputs("invalid or incomplete deflate data\n", stderr);
        break;
    case Z_MEM_ERROR:
        fputs("out of memory\n", stderr);
        break;
    case Z_VERSION_ERROR:
        fputs("zlib version mismatch!\n", stderr);
    }
}

int zdecomp(int len, FILE *file) {
    unsigned char in[CHUNK];
    unsigned char out[CHUNK];
    unsigned have;
    int* havePtr = &have;

    int avail_in = fread(in, 1, len, file);

    inf(avail_in, in, out, havePtr);

    for(int i=0; i<have; i++) {
        printf("%x:", out[i]);
    }
    printf("\n");
}