#include <stdio.h>
#include <stdlib.h>
#include <math.h>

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
    char *outputFile;
    int colorMapEntries = 110;

    if (argc < 5)
    {
        fprintf(stderr, "usage: %s width height colorMapFile dataFile [outputFile]\n", argv[0]);
        return 2;
    }
    //Set variables to user input
    width = atoi(argv[1]);
    height = atoi(argv[2]);
    colorMapFile = argv[3];
    dataFile = argv[4];
    outputFile = (argc > 5) ? argv[5] : "heatMap.png";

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

    //Read the file and allocate the data to store file values in an array
    int numvals = img_dims;
    double *data = malloc(numvals * sizeof(double));
    int numread = readData(dataFilePtr, data, numvals);

    // Increment by three channels for each pixel (RGBRGBRGB)
    for (p = img, i = 0; i < img_dims; i++, p += channels)
    {
        //Get the number
        double mysteryVal = data[i];

        //Find closest colorMap entry
        int closestIndex = 0;
        double minDifference = fabs(colorMap[0].val - mysteryVal);
        for(j = 0; j < colorMapEntries; j++) {
            double difference = fabs(colorMap[j].val - mysteryVal);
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
     * Write a PNG image
     */
    stbi_write_png(outputFile, width, height, channels, img, rowsize);
    printf("Wrote %s\n", outputFile);

   

    // Formal, free what we malloc
    free(img);
    free(data);
    free(colorMap);
    fclose(dataFilePtr);

    return 0;
} // main
