#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#include <sys/ioctl.h>
#include <linux/gpio.h>
#include <linux/ioctl.h>
#include <linux/spi/spidev.h>

#include "bmp.h"

// #define DEBUG_main 1
// #define DEBUG_converter 1

#define ScreenHeight 240
#define ScreenWidth 320

/* possible options in (linux source code) linux/include/uapi/linux/spi */
#define SPI_path "/dev/spidev0.0"
#define SPI_mode SPI_MODE_0
#define SPI_speed 10000000 // in Hz
#define LSB_or_MSB 0 // 0 (meaning MSB) or SPI_LSB_FIRST

#define GPIO_path "/dev/gpiochip0"

#define DC_PIN 24
#define RST_PIN 25
#define BLK_PIN 12

enum GPIO_methods {
    GPIO_DC, 
    GPIO_RST,
    GPIO_BLK
};

extern int OGImageWidth;
extern int background_image_height;
extern int background_image_width;

extern bool ogimage[7][5];

extern bool data[ScreenHeight][ScreenWidth];

extern int SPI;
extern int GPIO_fd;
extern struct gpiohandle_request GPIO_req;
extern struct gpiohandle_data GPIO_reqData;

void SetOGImageData(int ChosenNumber);

bool spi_transfer(const int len, BYTE *command);
bool spi_SendPile(const int size, BYTE *data);
bool GPIO_SetState(const enum GPIO_methods method, const bool state);

bool init(void);
bool startup(void);

bool SendImageDataPrep(void);
bool SetCoordinates(uint16_t MinX, uint16_t MinY, uint16_t MaxX, uint16_t MaxY);
bool FillWithWhite(void);

bool shutdown(void);

uint8_t *Converter_RGB666(FILE *inptr);
uint8_t *downscaler(const uint8_t *array, int FromWidth, int FromHeight, const int ToWidth, const int ToHeight);