#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void intcat(unsigned char pdf[], pdfmeta meta, int num);
int calcLen(unsigned char pdf[]);
int intlen(int num);

// ./writePdf outfile width height hexadecimal (in text)
void writePdf(unsigned char *infile, char *outfile, unsigned long  *width, unsigned long  *height) {
    FILE *file = fopen(outfile, "wb");
    pdfmeta meta;

    meta.width = width[0];
    meta.height = height[0];
    meta.imglen = (meta.width*meta.height*3*2)+1; // (px width * px height * 3 rgb per pixel * 2 ascii per hex) + EOD(indicated by >)
    
    // set content scale & find content length
    unsigned char *scale = calloc(10+sizeof(meta.width)+sizeof(meta.height), 1);
    intcat(scale, meta, meta.width);
    strcat(scale, " 0 0 ");
    intcat(scale, meta, meta.height);
    strcat(scale, " 0 0");
    // intcat(scale, meta, meta.height);
    strcat(scale, " cm\n");
    meta.contlen = calcLen(scale)+11;

    unsigned char *pdf = calloc(1000+meta.width*3*2*meta.height, 1);
    strcat(pdf, "%PDF-1.4\n1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>"
        "\nendobj\n3 0 obj\n<< /Type /Page /Parent 2 0 R /Resources 4 0 R /MediaBox [0 0 ");
    intcat(pdf, meta, meta.width);
    strcat(pdf, " ");
    intcat(pdf, meta, meta.height);
    strcat(pdf, "] /Contents 6 0 R >>\nendobj\n4 0 obj");
    
    meta.exref4 = calcLen(pdf)-7;
    strcat(pdf, "\n<< /ProcSet [/PDF /ImageC] /XObject << /Im1 5 0 R >> >>\nendobj\n5 0 obj");
    meta.exref5 = calcLen(pdf)-7;
    strcat(pdf, "\n<< /Type /XObject /Subtype /Image /Width ");

    intcat(pdf, meta, meta.width);
    strcat(pdf, " /Height ");
    intcat(pdf, meta, meta.height);
    strcat(pdf, " /ColorSpace /DeviceRGB /BitsPerComponent 8 /Length ");
    intcat(pdf, meta, meta.imglen);
    strcat(pdf, " /Filter /ASCIIHexDecode >>\nstream\n");

    unsigned char *hold = calloc(meta.width*2*3*meta.height, 1);
    printf("------------\n");
    printf("width:%d, height:%d\n", meta.width, meta.height);

    for (int i=meta.height-1; i>=0; i--) {
        for(int x=0; x<meta.width*3; x++) {
            sprintf(hold+(meta.width*3*i+x*2), "%02x", (infile+(meta.width*3+1)*(meta.height-1-i)+1+x)[0]);
        }
        strcat(pdf, (hold+(meta.width*3*i)));
    }
    strcat(pdf, ">");

    strcat(pdf, "\nendstream\nendobj\n6 0 obj");

    meta.exref6 = calcLen(pdf)-7;
    strcat(pdf, "\n<< /Length ");
    intcat(pdf, meta, meta.contlen);
    strcat(pdf, " >>\nstream\nq\n");
    strcat(pdf, scale); // scaling
    strcat(pdf, "/Im1 Do\nQ\nendstream\nendobj\n");
    meta.stExref = calcLen(pdf);
    strcat(pdf, "xref\n0 7\n0000000000 65535 f\n0000000009 00000 n\n0000000058 00000 n\n0000000115 00000 n\n");
    
    for (int i=10; i>intlen(meta.exref4); i--) { strcat(pdf,  "0"); }
    intcat(pdf, meta, meta.exref4);
    strcat(pdf,  " 00000 n\n");

    for (int i=10; i>intlen(meta.exref5); i--) { strcat(pdf,  "0"); }
    intcat(pdf, meta, meta.exref5);
    strcat(pdf,  " 00000 n\n");

    for (int i=10; i>intlen(meta.exref6); i--) { strcat(pdf,  "0"); } // write "0" for the amount of numbers meta.exref6 has (by writing int to char then counting it)
    intcat(pdf, meta, meta.exref6);
    strcat(pdf,  " 00000 n\ntrailer\n<< /Size 7 /Root 1 0 R >>\nstartxref\n");

    intcat(pdf, meta, meta.stExref);
    strcat(pdf, "\n\%\%EOF\n");

    meta.totallen = calcLen(pdf);

    fwrite(pdf, meta.totallen, 1, file);
    free(pdf);
    fclose(file);
}

void intcat(unsigned char pdf[], pdfmeta meta, int num) {
    sprintf(meta.strHold, "%d", num);
    strcat(pdf, meta.strHold);
}
int intlen(int num) {
    char len[10];
    sprintf(len, "%d", num);
    num = calcLen(len);
    return num;
}

int calcLen(unsigned char pdf[]) {
    int len=0;
    while (pdf[len] != 00) { len++; }
    return len;
}