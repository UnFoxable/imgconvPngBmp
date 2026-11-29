#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "zlib.h"

int main(int argc, char *argv[]) {
    unsigned char buffer[256];
    unsigned char dest[256];

    FILE *file = fopen(argv[1], "r");
    int size = fread(buffer, 1, 32, file);

    uLongf destLen = sizeof(dest);

    uncompress(dest, &destLen, buffer, (uLong)size);
    fclose(file);

    for(int i=0; i<30; i++) {
        printf("%02x:", dest[i]);
    }
}