#include <unistd.h>
#include <stdio.h>
#include <periphery/gpio.h>
#include <periphery/spi.h>
#include <stdbool.h>
#include <stdlib.h>
#include "lcd_driver.h"

extern int OGImageWidth;

void SetOGImageData(int ChosenNumber) {
    for (int a = 0; a < 7; a++) { // initialise ogimage
        for (int b = 0; b < 5; b++) {
            ogimage[a][b] = 0;
        }
    }
    switch (ChosenNumber) { // 1 black 0 white
        case 1:
            OGImageWidth = 3;
            for (int a = 0; a < 7; a++) {
                ogimage[a][2] = 1;
            }
            ogimage[1][1] = 1;
            ogimage[2][0] = 1;
            ogimage[2][1] = 1;
            break;
        case 2:
            for (int a = 0; a < 4; a++) {
                ogimage[6][a] = 1;
            }
            ogimage[0][1] = 1; ogimage[0][2] = 1; 
            ogimage[1][0] = 1; ogimage[1][3] = 1;
            ogimage[2][3] = 1;
            ogimage[3][2] = 1;
            ogimage[4][1] = 1;
            ogimage[5][0] = 1;
            break;
        case 3:
            for (int a = 1; a < 6; a++) {
                ogimage[a][3] = 1;
            } ogimage[3][3] = 0;
            for (int a = 0; a < 7; a = a + 3) {
                ogimage[a][1] = 1;
                ogimage[a][2] = 1;
            } ogimage[1][0] = 1; ogimage[5][0] = 1;
            break;
        case 4:
            for (int a = 0; a < 7; a++) {
                ogimage[a][3] = 1;
            }
            for (int a = 0; a < 3; a++) {
                ogimage[3][a] = 1;
            }
            ogimage[1][2] = 1; ogimage[2][1] = 1;
            break;
        case 5:
            for (int a = 0; a < 4; a++) {
                ogimage[0][a] = 1;
            }
            for (int a = 0; a < 3; a++) {
                ogimage[3][a] = 1;
                ogimage[6][a] = 1;
            } // ogimage[3][3] = 1;
            ogimage[1][0] = 1; ogimage[2][0] = 1; 
            ogimage[4][3] = 1; ogimage[5][3] = 1;
            break;
        case 6:
            for (int a = 0; a < 7; a++) {
                ogimage[a][0] = 1;
            }
            for (int a = 1; a < 4; a++) {
                ogimage[0][a] = 1;
                ogimage[4][a] = 1;
                ogimage[6][a] = 1;
            }
            ogimage[1][3] = 1;
            ogimage[4][3] = 1;
            ogimage[5][3] = 1;
            ogimage[6][3] = 0;
            break;
        case 7:
            for (int a = 0; a < 4; a++) {
                ogimage[0][a] = 1;
            }
            ogimage[1][3] = 1;
            ogimage[2][2] = 1;
            ogimage[3][2] = 1;
            ogimage[4][1] = 1;
            ogimage[5][1] = 1;
            ogimage[6][0] = 1;
            break;
        case 8:
            for (int a = 0; a < 7; a++) {
                ogimage[a][0] = 1;
                ogimage[a][3] = 1;
            } ogimage[3][0] = 0; ogimage[3][3] = 0;
            for (int a = 0; a < 7; a = a + 3) {
                ogimage[a][1] = 1;
                ogimage[a][2] = 1;
            }
            break;
        case 9:
            for (int a = 0; a < 7; a++) {
                ogimage[a][3] = 1;
            }
            for (int a = 0; a < 3; a++) {
                ogimage[0][a] = 1;
                ogimage[3][a] = 1;
                ogimage[6][a] = 1;
            }
            ogimage[1][0] = 1;
            ogimage[2][0] = 1;
            break;
    }
}