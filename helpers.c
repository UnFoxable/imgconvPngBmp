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

// Source - https://www.w3.org/TR/png/#samplecrc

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

// print buffer
void printbuff(unsigned char *infile, int width, int height) {
    for(int h=1; h<=height; h++) {
        for(int w=1; w<width*3+1; w++) {
            printf("%02x", (infile+w*h)[0]);
        } 
        printf("\n");
    }
    return;
}

void cleanbuff(unsigned char *buffer, unsigned long length) {
  for(int i=0; i<length; i++) {
    buffer[i] = 0;
  }
  return;
};