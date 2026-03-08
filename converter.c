#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <periphery/gpio.h>
#include <periphery/spi.h>

#include "lcd_driver.h"

extern int background_image_height;
extern int background_image_width;

uint8_t *Converter_RGB666(FILE *inptr) {
    // Read in file's BITMAPFILEHEADER
    BITMAPFILEHEADER bf;
    fread(&bf, sizeof(BITMAPFILEHEADER), 1, inptr);

    // Read infile's BITMAPINFOHEADER
    BITMAPINFOHEADER bi;
    fread(&bi, sizeof(BITMAPINFOHEADER), 1, inptr);

    // Ensure infile is (likely) a 24-bit uncompressed BMP 4.0
    if (bf.bfType != 0x4d42 || bf.bfOffBits != 54 || bi.biSize != 40 ||
        bi.biBitCount != 24 || bi.biCompression != 0) {
        fclose(inptr);
        printf("Unsupported file format.\n(24-bit bmp)\n");
        return NULL;
    }

    // Get image's dimensions
    background_image_height = abs(bi.biHeight);
    background_image_width = bi.biWidth;

    // Allocate memory for image
    RGBTRIPLE(*image)[background_image_width] = calloc(background_image_height, background_image_width * sizeof(RGBTRIPLE));
    if (image == NULL) {
        printf("Not enough memory to store image.\n(converter_main())\n");
        fclose(inptr);
        return NULL;
    }

    // Determine padding for scanlines
    int padding = (4 - (background_image_width * sizeof(RGBTRIPLE)) % 4) % 4;

    // Iterate over infile's scanlines
    for (int i = 0; i < background_image_height; i++) {
        // Read row into pixel array
        fread(image[i], sizeof(RGBTRIPLE), background_image_width, inptr);

        // Skip over padding
        fseek(inptr, padding, SEEK_CUR);
    }

    const int height = background_image_height; const int width = background_image_width;
    uint8_t *converted_image = malloc(height*width*sizeof(uint8_t)*3);
    if (converted_image == NULL) {
        printf("Not enough memory to store converted_image.\nConverter_RGB666\n");
        fclose(inptr);
        free(image);
        return NULL;
    }
    for (int a = 0; a < height; a++) {
        for (int b = 0; b < width; b++) {
            int TMP_c = 0;
            // "Cb" = Converted blue
            BYTE Cr = (image[a][b].rgbtRed * 63) / 255;
            *(converted_image+(width*a*3)+(b*3)+TMP_c) = Cr << 2;
            TMP_c++;

            BYTE Cg = (image[a][b].rgbtGreen * 63) / 255;
            *(converted_image+(width*a*3)+(b*3)+TMP_c) = Cg << 2;
            TMP_c++;

            BYTE Cb = (image[a][b].rgbtBlue * 63) / 255;
            *(converted_image+(width*a*3)+(b*3)+TMP_c) = Cb << 2;
            printf(
            "b: %x cb: %x CIb: %x  g: %x cg: %x CIg: %x r: %x cr: %x  CIr: %x\n",
            image[a][b].rgbtBlue, Cb, *(converted_image+(width*a*3)+(b*3)+2),
            image[a][b].rgbtGreen, Cg, *(converted_image+(width*a*3)+(b*3)+1),
            image[a][b].rgbtRed, Cr, *(converted_image+(width*a*3)+(b*3)+0)
            );
        }
    }
    // Free memory for image
    fclose(inptr);
    free(image);
    return converted_image;
}

uint8_t *downscaler(const uint8_t *array, int FromWidth, int FromHeight, const int ToWidth, const int ToHeight) {
    if (ToWidth > FromWidth || ToHeight > FromHeight) {
        printf("\nPossible misuse of converter_main() function: there's nothing to downscale\nToWidth/ToHeight cannot be bigger than FromWidth/FromHeight!\ndownscaler()\n\n");
        return NULL;
    }

    uint8_t *NewArray_TMP = malloc(sizeof(uint8_t)*3*ToWidth*FromHeight);
    if (NewArray_TMP == NULL) {
        printf("Not enough memory to malloc NewArray_TMP in downscaler\n");
        return NULL;
    }

    const int DBA_width = (float) FromWidth / ToWidth * 1000;
    int counter = 0;
    for (int h = 0; h < FromHeight; h++, counter = 0) {
        for (int w = 0; w < (FromWidth*1000) && counter < ToWidth; w = w + DBA_width, counter++) {
            for (int c = 0; c < 3; c++) {
                *(NewArray_TMP+(counter*3)+(h*ToWidth*3)+c) = *(array+((w/1000)*3)+(h*FromWidth*3)+c);
            }
        }
    }

    uint8_t *NewArray = malloc(sizeof(uint8_t)*3*ToWidth*ToHeight);
    if (NewArray == NULL) {
        printf("Not enough memory to malloc NewArray in downscaler\n");
        return NULL;
    }

    const int DBA_height = (float) FromHeight / ToHeight * 1000;
    counter = 0;
    for (int w = 0; w < ToWidth; w++, counter = 0) {
            for (int h = 0; h < (FromHeight*1000) && counter < ToHeight; h = h + DBA_height, counter++) {
                for (int c = 0; c < 3; c++) {
                    *(NewArray+(w*3)+(counter*ToWidth*3)+c) = *(NewArray_TMP+(w*3)+(ToWidth*(h/1000)*3)+c);
                }
            }
    } free(NewArray_TMP);

    return NewArray;
}