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