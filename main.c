#include <unistd.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

#include "lcd_driver.h"

#define OGImageHeight 7

int background_image_height;
int background_image_width;

// designed for and tested on Raspberry Pi (Zero 2w)

// Error handling logic: if API returns true (bool), begin shutdown
// ex. if a problem is found whilst inside 'spi_SendPile',
// the API itself will print out a message and return 1,
// letting main() handling the rest of shutdown

// GPIO_SetState(GPIO_DC, state) = physical line that tells the device
// whether a command or data is incoming
// false = command; true = data

// 7-5 is the max size of fonts
bool ogimage[7][5];

// 4, because most use that much as default, changed otherwise
int OGImageWidth = 4;

int main(int argc, char *argv[]) {
	if (argc != 3) {
		printf("Usage: ./spi (factor) image.bmp\n");
		return 1;
	}

	int factor = atoi(argv[1]);
	char *image_bmp = argv[2];

	int MaxHeight = ScreenHeight / OGImageHeight;
	if (factor > MaxHeight) {
		printf("Usage: ./spi (factor)\nMax Factor: %i\n", MaxHeight);
		return 1;
	}

    FILE *inptr = fopen(image_bmp, "r");
    if (inptr == NULL) {
        printf("Could not open %s!\n", image_bmp);
        return 1;
    }

	if (init()) {
		printf("Problem in init()!\n");
		fclose(inptr);
		return 1;
	}
	if (startup()) {
		printf("Problem in startup()!\n");
		shutdown(); fclose(inptr);
		return 1;
	}
	if (FillWithWhite()) {
		printf("Problem in FillWithWhite()\n");
		shutdown(); fclose(inptr);
		return 1;
	}

	uint8_t *background = Converter_RGB666(inptr);
	if (background == NULL) return 1;
	fclose(inptr);
	#ifdef DEBUG_main
		printf("Converter_RGB565() successful!\n");
	#endif

	if (background_image_width > ScreenWidth || background_image_height > ScreenHeight) {
		uint8_t *TMP = downscaler(background, background_image_width, background_image_height, ScreenWidth, ScreenHeight);
		if (TMP == NULL) return 1;
		free(background);
		background = TMP;
	}
	#ifdef DEBUG_main
		printf("downscaler() successful!\n");
	#endif

	if (SetCoordinates(0, 0, (ScreenWidth-1), (ScreenHeight-1))) {
		printf("Problem in (background) SetCoordinates()!\n");
		shutdown();
		return 1;
	}
	#ifdef DEBUG_main
		printf("SetCoordinates() successful!\n");
	#endif

	if (SendImageDataPrep()) return 1;
	int ArraySize = (ScreenHeight*ScreenWidth*3);
	if (spi_SendPile(ArraySize, background)) return 1;
	#ifdef DEBUG_main
		printf("Background image spi_SendPile() successful!\n"); 
	#endif


int ChosenNumber = 0;
uint16_t Coordinate_NewImageWidth = 0;
uint16_t NewImageWidth = 0;
uint16_t NewImageHeight = 0;
uint16_t CurrentlyPushedWidth = 1;
while (true) {
	// Ask for a number
	printf("Szám 1-9, 0 a kilépéshez: ");
	scanf("%i", &ChosenNumber);

	// Check whether the number is valid and/or closing command is sent
	if (ChosenNumber == 0) {
		printf("Closing!\n");
		break;
	} else if (ChosenNumber > 9) {
		printf("Max number is 9!\n");
		break;
	} else {
		// Reset it back to 4
		OGImageWidth = 4;

		// Sets the (chosen number's) font's  data (and, in some cases, size) into a matrix-array
		SetOGImageData(ChosenNumber);

		// Calculate coordinates for pushing & scaling
		Coordinate_NewImageWidth = OGImageWidth * factor + CurrentlyPushedWidth;
		NewImageWidth = OGImageWidth * factor;
		NewImageHeight = OGImageHeight * factor;

		// Check for bleeding past edge and preventing it
		if (Coordinate_NewImageWidth > ScreenWidth) {
			printf("\nOut of bounds! Screen edge reached!\n");
			break;
		}

		// Set targeted coordinates
		if (SetCoordinates(CurrentlyPushedWidth, 1, Coordinate_NewImageWidth - 1, NewImageHeight)) {
			printf("Problem in SetCoordinates()!\n");
			shutdown();
			return 1;
		}
		CurrentlyPushedWidth = Coordinate_NewImageWidth + 1;


		// start scaling it up by 'factor' amount
		bool newimage[NewImageHeight][NewImageWidth];

		for (int y = 0; y < OGImageHeight; y++) {
			for (int x = 0; x < OGImageWidth; x++) {
				for (int newY = y * factor; newY < y * factor + factor; newY++) {
					for (int newX = x * factor; newX < x * factor + factor; newX++) {
						newimage[newY][newX] = ogimage[y][x];
					}
				}
			}
		}

		BYTE whitep[3] = { 0x00, 0x00, 0x00 };
		BYTE blackp[3] = { 0xFC, 0xFC, 0xFC };

		if (SendImageDataPrep()) return 1;

		for (int a = 0; a < NewImageHeight; a++) {
			for (int b = 0; b < NewImageWidth; b++) {
				if (newimage[a][b] == 1) {
					spi_transfer(3, blackp);
				} else spi_transfer(3, whitep);
			}
		}
		
	}
}

	if (shutdown()) {
		printf("Problem in shutdown()!\n");
		return 1;
	}
	return 0;
}