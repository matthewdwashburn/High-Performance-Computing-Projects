#include <stdio.h>
#include <stdlib.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image/stb_image_write.h"
#include "readData.c"
#include "colorMap.c"

int main(int argc, char **argv)
{
    int i;
    int j;
    int width, height;
    unsigned char *img, *p;
    long ra_size;
    long img_dims;
    int channels = 3; // R G B
    int rowsize;
    unsigned char val;
    char *colorMapFile;
    char *dataFile;
    int colorMapEntries = 100;

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s imageheight\n", argv[0]);
        return 2;
    }
    //Set variables to user input
    width = atoi(argv[1]);
    height = atoi(argv[2]);
    colorMapFile = argv[3];
    dataFile = argv[4];

    img_dims = width * height;  // # of pixels
    rowsize = width * channels; // bytes per row (3 per pixel)
    ra_size = height * rowsize; // total # of bytes needed

    // Malloc memory for the array that fits all the integers in the data file and therefore the final image
    img = malloc(ra_size);

    // load the color map in
    struct colorMap *colorMap = loadColorMap(colorMapFile, img_dims);

    // data file ptr
    FILE *dataFilePtr = fopen(dataFile, "r");

    //Check if file opening worked
    if (dataFilePtr == NULL) {
    fprintf(stderr, "Error opening data file\n");
    return 1;
    }

    //Read the file and allocate the data to store file integers in an array
    int numints = img_dims;
    int *data = malloc(numints * sizeof(int));
    int numread = readData(dataFilePtr, data, numints);

    // Increment by three channels for each pixel (RGBRGBRGB)
    for (p = img, i = 0; i < img_dims; i++, p += channels)
    {
        //Get the number 
        int mysteryVal = data[i];

        //Find closest colorMap entry
        int closestIndex = 0;
        int minDifference = abs(colorMap[0].val - mysteryVal);
        for(j = 0; j < colorMapEntries; j++) {
            int difference = abs(colorMap[j].val - mysteryVal);
            if(difference < minDifference) {
                minDifference = difference;
                closestIndex = j;
            }
        }
        //Set colors to closest value for this pixel
        *p = colorMap[closestIndex].red; // R
        *(p + 1) = colorMap[closestIndex].green;  // G
        *(p + 2) = colorMap[closestIndex].blue; // B
    } // next pixel

    /*
     * Write a PNG image depending on which mystery data set was used:
     */
    if(strcmp(dataFile, "mystery1.data") == 0) {
        stbi_write_png("mystery1Color.png", width, height, channels, img, rowsize);
    } else if(strcmp(dataFile, "mystery2.data") == 0) {
        stbi_write_png("mystery2Color.png", width, height, channels, img, rowsize);
    } else if(strcmp(dataFile, "mystery3.data") == 0) {
        stbi_write_png("mystery3Color.png", width, height, channels, img, rowsize);
    } else if(strcmp(dataFile, "mystery4.data") == 0) {
        stbi_write_png("mystery4Color.png", width, height, channels, img, rowsize);
    } else if(strcmp(dataFile, "mystery5.data") == 0) {
        stbi_write_png("mystery5Color.png", width, height, channels, img, rowsize);
    } else {
        stbi_write_png("dataColor.png", width, height, channels, img, rowsize);
    }
   

    // Formal, free what we malloc
    free(img);
    free(data);
    free(colorMap);
    fclose(dataFilePtr);

    return 0;
} // main
