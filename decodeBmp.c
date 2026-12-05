#include <stdio.h>
#include <stdlib.h>
// #include <string.h>
// #include <stdint.h>
// #include <math.h>
#include <stdbool.h>

unsigned char *decodeBmp(char *infile, unsigned long int *width, unsigned long int *height) {
    unsigned char *buffer = calloc(300, 1);
    FILE *file = fopen(infile, "rb");
    bmpmeta meta;

    // Find necessary file headers
    /*
    Size - Total File Size
    Offset - where imgData starts
    width - img width
    height - img height
    DibLen - length of header
    bitSizeImage - size of image in bits
    bitClrUsed - must be 0
    bitClrImportant - must be 0
    */

    fread(buffer, 2, 1, file);
    if (buffer[0] != 0x42 || buffer[1] != 0x4d) { printf("Bmp Malformed, wrong file type"); exit(1); }
    meta.size = sendian(readBuff(file, buffer, true));
    if (readBuff(file, buffer, true) != 0) { printf("Bmp Malformed, reserved bits are set"); exit(1); }
    meta.offset = sendian(readBuff(file, buffer, true));
    fseek(file, 4, SEEK_CUR);
    meta.width = width[0] = sendian(readBuff(file, buffer, true));
    meta.height = height[0] = sendian(readBuff(file, buffer, true));
    fseek(file, 2, SEEK_CUR);
    if (readBuff(file, buffer, false) != 0x18) { printf("application only supports 24 bits per pixel"); exit(1); }
    fseek(file, 1, SEEK_CUR);
    if (readBuff(file, buffer, true) != 0) { printf("application does not support bitmap compression"); exit(1); }
    fseek(file, meta.offset, SEEK_SET);
    
    // Decode BMP pixel data to trash-r-g-b * width * height
    int pad = meta.width % 4;
    int hold = 0, loc = 0;
    buffer = realloc(buffer, meta.width*3*meta.height+meta.height+meta.height*pad);

    for (int i=meta.height-1; i>=0; i--) {
        fread(buffer+(meta.width*3)*i, 1, 1, file);
        fseek(file, -1, SEEK_CUR); // Create space for filter bit when converting to png
        fread(buffer+(meta.width*3+1)*i, meta.width*3, 1, file);
        fseek(file, pad, SEEK_CUR); // Ignore padding

        for(int w=0; w<(meta.width*3); w+=3) {
            loc = (meta.width*3+1)*i+w;
            // printf(" width - %d, loc - %d\n", w, loc);
            
            // Hold first hex
            hold = buffer[loc+1];
            // Set first hex to third hex
            buffer[loc+1] = buffer[loc+2];
            // Set third hex to first hex
            buffer[loc+2] = hold;
        }
    }

    fclose(file);
    FILE *tmp = fopen("out.txt", "wb");
    fwrite(buffer, meta.width*3*meta.height, 1, tmp);
    fclose(tmp);

    return buffer;
}