#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "zlib.h"

#define CHUNK 16384

/* Decompress from file source to file dest until stream ends or EOF.
   inf() returns Z_OK on success, Z_MEM_ERROR if memory could not be
   allocated for processing, Z_DATA_ERROR if the deflate data is
   invalid or incomplete, Z_VERSION_ERROR if the version of zlib.h and
   the version of the library linked do not match, or Z_ERRNO if there
   is an error reading or writing the files. */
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

int zdecomp(int argc, char *argv[]) {
    FILE *source = fopen(argv[1], "r");

    unsigned char in[CHUNK];
    unsigned char out[CHUNK];
    unsigned have;
    int* havePtr = &have;

    int avail_in = fread(in, 1, CHUNK, source);

    inf(avail_in, in, out, havePtr);

    for(int i=0; i<have; i++) {
        printf("%x:", out[i]);
    }

    fclose(source);
}

/* VERSION 2 */
int inf(int availIn, unsigned char in[], unsigned char out[], int* havePtr) {
    int ret;
    z_stream strm;

    /* allocate inflate state */
    strm.zalloc = Z_NULL;
    strm.zfree = Z_NULL;
    strm.opaque = Z_NULL;
    strm.avail_in = availIn;
    strm.next_in = in;
    ret = inflateInit(&strm);
    if (ret != Z_OK)
        return ret;

    /* decompress until deflate stream ends or end of file */
    // do {
        // strm.avail_in = availIn;
        // if (ferror(source)) {
        //     (void)inflateEnd(&strm);
        //     return Z_ERRNO;
        // }
        // if (strm.avail_in == 0)
        //     break;
        // strm.next_in = in;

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
    // } while (ret != Z_STREAM_END);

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