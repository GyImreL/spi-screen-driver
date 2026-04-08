#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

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
        fclose(inptr); shutdown();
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
        fclose(inptr); shutdown();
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
        fclose(inptr); free(image);
        return NULL;
    }
    for (int a = 0; a < height; a++) {
        for (int b = 0; b < width; b++) {
            int TMP_c = 0;
            // "Cb" = Converted blue
            BYTE Cr = (image[a][b].rgbtRed * 63) / 255;
            *(converted_image+(width*a*3)+(b*3)+TMP_c) = ~(Cr << 2);
            TMP_c++;

            BYTE Cg = (image[a][b].rgbtGreen * 63) / 255;
            *(converted_image+(width*a*3)+(b*3)+TMP_c) = ~(Cg << 2);
            TMP_c++;

            BYTE Cb = (image[a][b].rgbtBlue * 63) / 255;
            *(converted_image+(width*a*3)+(b*3)+TMP_c) = ~(Cb << 2);

            #ifdef DEBUG_converter
                printf(
                "b: %x cb: %x CIb: %x  g: %x cg: %x CIg: %x r: %x cr: %x  CIr: %x\n",
                image[a][b].rgbtBlue, Cb, *(converted_image+(width*a*3)+(b*3)+2),
                image[a][b].rgbtGreen, Cg, *(converted_image+(width*a*3)+(b*3)+1),
                image[a][b].rgbtRed, Cr, *(converted_image+(width*a*3)+(b*3)+0)
                );
            #endif
        }
    }

    free(image);
    return converted_image;
}

uint8_t *downscaler_horizontal(const uint8_t *OldArray, int FromWidth, int FromHeight, const int ToWidth, const int ToHeight) {
    // Please only use through downscaler()
    // Horizontally downscales "OldArray", duh
    uint8_t *NewArray = malloc(sizeof(uint8_t)*3*ToWidth*FromHeight);
    if (NewArray == NULL) {
        printf("Not enough memory to malloc NewArray_TMP in downscaler\n");
        shutdown();
        return NULL;
    }

    const int DBA_width = (float) FromWidth / ToWidth * 1000;
    int counter = 0;
    for (int h = 0; h < FromHeight; h++, counter = 0) {
        for (int w = 0; w < (FromWidth*1000) && counter < ToWidth; w = w + DBA_width, counter++) {
            for (int c = 0; c < 3; c++) {
                *(NewArray+(counter*3)+(h*ToWidth*3)+c) = *(OldArray+((w/1000)*3)+(h*FromWidth*3)+c);
            }
        }
    }
    return NewArray;
}

uint8_t *downscaler_vertical(const uint8_t *OldArray, int FromWidth, int FromHeight, const int ToWidth, const int ToHeight) {
    // Please only use through downscaler()
    // Vertically downscales "OldArray", duh
    uint8_t *NewArray = malloc(sizeof(uint8_t)*3*ToWidth*ToHeight);
    if (NewArray == NULL) {
        printf("Not enough memory to malloc NewArray in downscaler\n");
        shutdown();
        return NULL;
    }

    const int DBA_height = (float) FromHeight / ToHeight * 1000;
    int counter = 0;
    for (int w = 0; w < ToWidth; w++, counter = 0) {
            for (int h = 0; h < (FromHeight*1000) && counter < ToHeight; h = h + DBA_height, counter++) {
                for (int c = 0; c < 3; c++) {
                    *(NewArray+(w*3)+(counter*ToWidth*3)+c) = *(OldArray+(w*3)+(ToWidth*(h/1000)*3)+c);
                }
            }
    } 
    return NewArray;
}

uint8_t *downscaler(const uint8_t *array, int FromWidth, int FromHeight, const int ToWidth, const int ToHeight) {
    if (ToWidth < FromWidth && ToHeight < FromHeight) {
        uint8_t *downscaled_hd = downscaler_horizontal(array, FromWidth, FromHeight, ToWidth, ToHeight);
        uint8_t *downscaled_vd = downscaler_vertical(downscaled_hd, ToWidth, FromHeight, ToWidth, ToHeight);
        free(downscaled_hd); return downscaled_vd;
    } else if (ToWidth < FromWidth && ToHeight >= FromHeight) {
        uint8_t *downscaled_hd = downscaler_horizontal(array, FromWidth, FromHeight, ToWidth, ToHeight);
        return downscaled_hd;
    } else if (ToWidth >= FromWidth && ToHeight < FromHeight) {
        uint8_t *downscaled_vd = downscaler_vertical(array, FromWidth, FromHeight, ToWidth, ToHeight);
        return downscaled_vd;
    } else {
        printf("\nPossible misuse of downscaler() function: there's nothing to downscale\nToWidth and ToHeight cannot be bigger than FromWidth and FromHeight!\n\n");
        shutdown();
        return NULL;
    }
}

uint8_t *upscaler_factor() {
    return NULL;
    // TODO
}