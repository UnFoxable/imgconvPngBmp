#include <stdio.h>
#include <string.h>
#include <stdlib.h>

struct meta {
    int width;
    int height;
    int contlen;
    int imglen;
    long int exref5;
    int exlen5;
    long int exref6;
    int exlen6;
    int stExref;
    int totallen;
    char strHold[256];
};
typedef struct meta meta;

void intcat(unsigned char pdf[], meta meta, int num);
int calcLen(unsigned char pdf[]);

int main(int argc, char *argv[]) {
    FILE *file = fopen(argv[1], "wb");
    meta meta;

    meta.width = atoi(argv[2]);
    meta.height = atoi(argv[3]);
    meta.imglen = (meta.width*meta.height*3*2)+1; // (px width * px height * 3 rgb per pixel * 2 ascii per hex) + EOD(indicated by >)
    meta.contlen = 30;
    meta.exref5 = 290;
    meta.exlen5 = 0;
    meta.exref6 = 463;
    meta.exlen6 = 3;
    meta.stExref = 546;
    
    unsigned char *pdf = calloc(1000, 1);
    strcat(pdf, "%PDF-1.4\n1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n3 0 obj\n<< /Type /Page /Parent 2 0 R /Resources 4 0 R /MediaBox [0 0 612 792] /Contents 6 0 R >>\nendobj\n4 0 obj\n<< /ProcSet [/PDF /ImageC] /XObject << /Im1 5 0 R >> >>\nendobj\n5 0 obj");
    // meta.exref5 = calcLen(pdf);
    strcat(pdf, "\n<< /Type /XObject /Subtype /Image /Width ");
    intcat(pdf, meta, meta.width);
    strcat(pdf, " /Height ");
    intcat(pdf, meta, meta.height);
    strcat(pdf, " /ColorSpace /DeviceRGB /BitsPerComponent 8 /Length ");
    intcat(pdf, meta, meta.imglen);
    strcat(pdf, " /Filter /ASCIIHexDecode >>\nstream\n");
    strcat(pdf, argv[4]);
    strcat(pdf, ">");
    strcat(pdf, "\nendstream\nendobj\n6 0 obj");
    meta.exref6 = calcLen(pdf);
    strcat(pdf, "\n<< /Length ");
    intcat(pdf, meta, meta.contlen);
    strcat(pdf, " >>\nstream\nq\n");
    strcat(pdf, "132 0 0 132 45 140 cm\n"); // scaling
    strcat(pdf, "/Im1 Do\nQ\nendstream\nendobj\nxref\n0 7\n0000000000 65535 f\n0000000009 00000 n\n0000000058 00000 n\n0000000115 00000 n\n0000000219 00000 n\n0000000290 00000 n\n");
    // for (int i=10; i>meta.exlen5; i--) { strcat(pdf,  "0"); }
    // intcat(pdf, meta, meta.exref5);
    // strcat(pdf,  " 00000 n\n");
    for (int i=10; i>meta.exlen6; i--) { strcat(pdf,  "0"); }
    intcat(pdf, meta, meta.exref6);
    strcat(pdf,  " 00000 n\ntrailer\n<< /Size 7 /Root 1 0 R >>\nstartxref\n");
    intcat(pdf, meta, meta.stExref);
    strcat(pdf, "\n\%\%EOF\n");

    // Keep track of bytes and only write necessary
    // Keep track of bytes and write lengths
    // Add padding to numbers
    meta.totallen = calcLen(pdf);

    fwrite(pdf, meta.totallen, 1, file);
    fclose(file);
}

void intcat(unsigned char pdf[], meta meta, int num) {
    sprintf(meta.strHold, "%d", num);
    strcat(pdf, meta.strHold);
}

int calcLen(unsigned char pdf[]) {
    int len=0;
    while (pdf[len] != 00) { len++; }
    return len;
}