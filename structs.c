struct pngmeta {
    int width;
    int height;
    int bitDepth;
    int colorType;
    int crc;
};
typedef struct pngmeta pngmeta;

struct pdfmeta {
    unsigned long int width;
    unsigned long int height;
    int contlen;
    int imglen;
    long int exref4;
    long int exref5;
    long int exref6;
    int stExref;
    int totallen;
    char strHold[256];
};
typedef struct pdfmeta pdfmeta;

struct bmpmeta {
    unsigned int long size;
    int offset;
    int DibLen;
    int width;
    int height;
    int pxBits;
    int bitCompression;
    int bitSizeImage;
    int bitClrUsed;
    int bitClrImportant;
};
typedef struct bmpmeta bmpmeta;

struct pngscanline {
    unsigned char *scanline1; // calculate scanline
    unsigned char *scanline2;
    unsigned char *scanline3;
    unsigned char *scanline4;
    unsigned char *scanline0;
    unsigned char *scanlineroot;
    unsigned long int filter0; // store filter result
    unsigned long int filter1;
    unsigned long int filter2;
    unsigned long int filter3;
    unsigned long int filter4;
    unsigned long int minfilter;
    unsigned char filterbit;
};
typedef struct pngscanline pngscanline;