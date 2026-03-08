#include "bmp.h"

#define DC_PIN 24
#define RST_PIN 25
#define BLK_PIN 12

#define ScreenHeight 240
#define ScreenWidth 320

extern int OGImageWidth;
extern int background_image_height;
extern int background_image_width;

extern bool ogimage[7][5];

extern bool data[ScreenHeight][ScreenWidth];

extern gpio_t *DC;
extern gpio_t *RST;
extern gpio_t *BLK;
extern spi_t *SPI;

void SetOGImageData(int ChosenNumber);

bool RSTToggle(bool state);
bool DCToggle(bool state);
bool BLKToggle(bool state);

bool SendImageDataPrep(void);
bool transfer_spi1(BYTE command);

bool init(void);
bool startup(void);
bool SetCoordinates(uint16_t MinX, uint16_t MinY, uint16_t MaxX, uint16_t MaxY);
bool shutdown(void);
bool FillWithWhite(void);

uint8_t *Converter_RGB666(FILE *inptr);
uint8_t *downscaler(const uint8_t *array, int FromWidth, int FromHeight, const int ToWidth, const int ToHeight);