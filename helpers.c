#include <stdio.h>
#include <stdbool.h>
#include <regex.h>

// Create integer from the buffer hex values
// Mainly used in decode files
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

int sendian(int endian) {
    return (endian & 0xff000000) >> 24 | (endian & 0x00ff0000) >> 8 | (endian & 0x0000ff00) << 8 | (endian & 0x000000ff) << 24;
}

int regmatch(char *string, char *reg, unsigned int amnt, regmatch_t offsets[]) {
    // Source - https://stackoverflow.com/a/1085120
    // Posted by Laurence Gonsalves, modified by community. See post 'Timeline' for change history
    // Retrieved 2026-12-05, License - CC BY-SA 3.0
    
    // Regex docs https://pubs.opengroup.org/onlinepubs/7908799/xsh/regexec.html

    regex_t regex;
    int reti;
    char msgbuf[100];

    /* Compile regular expression */
    reti = regcomp(&regex, reg, 0);
    if (reti) {
        fprintf(stderr, "Could not compile regex\n");
        return reti;
    }

    /* Execute regular expression */
    reti = regexec(&regex, string, (size_t)amnt, offsets, 0);

    /* Free memory allocated to the pattern buffer by regcomp() */
    regfree(&regex);
    return reti;
}