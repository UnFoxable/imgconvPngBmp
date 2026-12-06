# imgconvPngBmp
A command line tool in c to convert between png and bmp (and pdf)<br>

# About this project
A command line local image convertor in C. Not intended for production. (Does not support certain image features, such as grayscale and other colour palettes)<br>
Built as my final project for Harvard's online CS50x course.<br>

# Usage
### Build
```gcc imgConv.c -o imgConv -lz -lm```
### Running
```./imgConv <infile> <outfile>```
### Usage
- convert between png and bmp
- supports png Truecolour only (RGB, no alpha)
- can convert to pdf from either bmp or png, but not back

# CS50x README.md Description:
## Overview
This is an custom image converter that can convert between PNG, BMP (or bitmap) and PDF, though only one way for PDF.<br>
I originally wanted to add JPEG, but I decided against it as there were actually very few resources about how JPEG headers and such were formatted, with [JPEG.org](https://jpeg.org/jpeg/) themselves stating that "ISO/IEC never provided a reference software demonstrating a proper implementation of the standard".<br>
I did research other formats such as [GIF](https://en.wikipedia.org/wiki/GIF#Example_GIF_file) and [WebP](https://github.com/webmproject/libwebp) and am confident that I would be able to implement it, but due to the next CS50x year coming around I decided to stick with PNG and Bitmap.<br><br>
In regards to libraries, as this is meant to be mostly written by myself I (of course) didn't use any libraries that implemented the functions directly. I did however use one library which is the [zlib](https://zlib.net/) library for PNG compression and decompression.<br>
I've decided to include the libraries that were used for every file at the top of the file instead of only declaring it inside of imgConv.c (which is the main executable and the file to compile) as I thought it would be useful to see what dependencies each file needed for reference purposes.<br>
Throughout the project there are a few times where some code has been copy-pasted from online resources, each instance has a comment with the source noted as<br>
```// Source - https://source.com```<br>

## Structs.c & Helpers.c
Structs.c contains various custom structs that make it easier to mamage variables that are all associated with one item. I mainly made structs for the image headers, such as pngmeta which contains width, height, bitDepth, colorType and crc (cyclic redundancy check).<br>
Helpers.c contains functions that were commonly used throughout the project for resuability purposes. If the function is only used once, it is added to the bottom of it's respective file and a forward declaration is prepended at the top of the file just before main. Structs are *not* prepended to the top of the file, all structs were added to structs.c.

## imgConv.c
### Usage
As mentioned before, imgConv.c is the main executable file. It contains #include "file.c" at the top to allow it to use all of the other files, thus only imgConv.c needs to be compiled, there is no need to bind source files together. This program has only been tested in gcc and has proven to work with<br>
```gcc imgConv.c -o imgConv -lz -lm```<br>
```./imgConv <infile> <outfile>```<br>
binding the math and zlib libraries. This has only been tested on Arch Linux.<br>
### Contents
It stores the width and height in a long int pointer. This is because I wanted the functions to return multiple values, which C is unable to do. Thus, I passed in the pointers for the functions to write to the memory address directly.<br>
As for buffer, the "decode" functions all create thir own buffer and pass on the pointer to the buffer pointer declared in this file. This way, the main file can pass on the pointer rather than copying over the entire buffer one by one.<br>
The "write" functions take the buffer, width, height pointers as well as the second argument which is the file they will write to. The functions will read from the pointers that are passed to them, and can deduce the size of the pointer from width and height<br>
Internally, the buffers contain the image data int the format filterbit-red-green-blue. This is because PNG's have a filter bit, and it's faster to include the filter bit from the start and skip over it logically when reading it rather than creating a new buffer just to add a filterbit.<br>

#### regex helper
imgConv uses the regex.h library to detect what file extension you're translating from and to, and uses a custom helper function regmatch() which takes a unsigned char pointer, a regex string, a buffer for storing at what offset the match was found and the size of the buffer. It returns 0 on a success and 1 on a failure, and writes any offsets to the provided offset buffer. The offset must be declared with regmatch_t type.<br>

## decodePng.c
This happens to be the first file that I wrote. I mainly used the [wiki](https://en.wikipedia.org/wiki/PNG#Examples) and [w3.org docs](https://www.w3.org/TR/png/) as reference for the PNG format.<br>
The start of the PNG file detects the metadata, stores the data that is necessary and also prints out some of the information. According to the w3.org recommendations, it first checks whether the PNG identifier 0x89504E47 is there or not and after storing the image metadata, calculates and compares whether the CRC for the headers match. I've also made sure that the program fails gracefully if it detects anything that is malformed in the png metadata, or uses formats that this program does not support rather than failing later while running the code. As per the code, only the PNG colorType 2 (truecolour) is supported currently, which is the RGB format. Grayscale and alpha, as well as interlacing and indexing are not supported.<br>
**Quick Brief on PNGs: (ignore if familiar with png format)** The PNG format is in chunks, with the first "chunk" being the IHDR or the Image Header chunk. The next is the IDAT, or Image Data chunk. Every chunk is identified by a magic number, and contains some metadata such as how many bytes the chunk is. The PNG ends with an IEND or Image End magic number. However, there can be multiple IDAT chunks. Even though there are multiple IDAT chunks, all the chunks must be calculated together. As a PNG image is compressed using several methods, in order to calculate the actual PNG data, one must append all of the IDAT chunk data together and then decompress it together.<br>
After parsing the image metadata, I parse throught the IDAT data and create a merge buffer as well as an inBuff buffer. The inBuff buffer would store all of the data, with the size being determined from the ```(img.width*3+1)*img.height``` calculation. The merge buffer will take the data of the current IDAT chunk, calculate the CRC of the chunk, then append the data to the inBuff buffer. It will stop when the IEND magic number is detected. Then the data is uncompressed and all unnecessary memory is freed. It will then say whether the decompression failed.<br>
Now that the data has been gathered and decompressed, it will de-filter the data as [described](https://www.w3.org/TR/png/#9FtIntro).<br>
Then it will set the width and height of the data, and return the buffer back to imgConv.c<br>
### findHeaders function
At the start of the file, a findHeaders function is used to determine where the IHDR and IDAT chunks are located. Even though it is technically used, it would be easy to replace it with something more sensible. This function is abit of a legacy feature as I couldn't be bothered ot replace it.<br>

## writeBmp.c
This code writes the bitmap from the decoded data in decodePng. It hardcodes alot of information, and most of the meatdata is based off of the width and height that is provided. Honestly, why are they even there. The decoders can figure out how large the image is from the width and height, why do I need to add this too...<br>
Anyway then the file headers are determined and added to the fileHead[] variable. Then the information is written in bytes to a new file.<br>
As bitmap is just RGB, I only had to transform the data a little bit by swapping the green and blue bits, ignore the padding data when writing the data, and add a some padding as Bitmaps require the "width" of the image to be divisible by four, even if the actual width isn't. The code could stand to be slightly better by adding the transformations to a smaller buffer and writing that buffer to the file rather than creating a buffer for the entire file, but I'm already writing this.<br>

## writePdf.c
Pdf's are a massive pain in the ass. Which is why I only made writePdf, without a readPdf. This is because a pdf is basically a plaintext file written in a specific way. So it's really annoying to manipulate that text in C. Python would probably work better for this. I just hardcoded most of the data, and changed the mediaBox and stuff based on the width and height of the image. I also made a custom function to track the length of the pdf file since PDF's have an xref table at the bottom, used a struct to keep track of stuff, and made a custom intcat function to append integers to the file. It was made to complement the built-in strcat function in<br>
```#include <string.h>```<br>
It was also necessary to create a function that calculates the char length of an integer in order to create the xref table since it required a number with trailing zero's, but in char. So I had to find the location, change it from unsigned long int to char, then find the length of the char, then print the respective amount of zero's so that it was 10 zero's long (eg. 0000000082)<br>

## decodeBmp.c
Find all of the headers, then read the bitmap data while ignoring the padding and swapping the red and blue bits (don't ask me these 2 specifically, or why it changed), creating space for the filter bit and writing it all to a buffer. The I just pass on the buffer to imgConv.c

## writePng.c
Read all the header data, alot of it can be hardcoded, then create a ridiculous amount of variables because you have to calculate which filter type to use for every scanline and you either loop 6 times or use 6 times the variables.Use the zlib library to compress it, then just calculate the crc and add the IEND with it's CRC. I also have paeth function is this file, just copy pasted it from w3-org. The CRC was also pasted from w3-org.