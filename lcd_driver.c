#include <unistd.h>
#include <stdio.h>
#include <periphery/gpio.h>
#include <periphery/spi.h>
#include <stdbool.h>
#include <stdlib.h>
#include "lcd_driver.h"

bool data[ScreenHeight][ScreenWidth];

gpio_t *DC;
gpio_t *RST;
gpio_t *BLK;
spi_t *SPI;

bool RSTToggle(bool state) { // 0 off 1 on
	if (gpio_write(RST, state) != 0) {
		printf("Problem setting RST\n");
		return 1;
	} else return 0;
}
bool DCToggle(bool state) { // 0 off 1 on
	if (gpio_write(DC, state) != 0) {
		printf("Problem setting DC\n");
		return 1;
	} else return 0;
}
bool BLKToggle(bool state) { // 0 off 1 on
	if (gpio_write(BLK, state) != 0) {
		printf("Problem setting BLK\n");
		return 1;
	} else return 0;
}

bool SendImageDataPrep(void) {
	// this function lets the screen know that image data is about to be sent
	// has to be after SetCoordinates()!
	if (DCToggle(false)) return 1;
	BYTE RAMWRSet = 0x2C;
	if (transfer_spi1(RAMWRSet)) return 1;

	if (DCToggle(true)) return 1;

	return 0;
}

bool transfer_spi1(BYTE command) {
	if (spi_transfer(SPI, &command, NULL, 1) != 0) {
		printf("Problem with 1 byte SPI Transfer!!!\n"); return 1;
	} else return 0;
} // aka transfer 1 BYTE

bool init(void) {
	// initialise the handles

	// Open a new 'SPI' (periphery) handle (to use with other periphery-library APIs)
	SPI = spi_new();
	if (spi_open(SPI, "/dev/spidev0.0", 0, 10000000) != 0) {
		printf("SPI device not connected\n");
		return 1;
	}

	DC = gpio_new();
	RST = gpio_new();
	BLK = gpio_new();

	// DC data/command; RST reset; BLK backlight handle openings
	int init_dc = gpio_open(DC,  "/dev/gpiochip0", DC_PIN, GPIO_DIR_OUT);
	int init_rst = gpio_open(RST, "/dev/gpiochip0", RST_PIN, GPIO_DIR_OUT);
	int init_blk = gpio_open(BLK, "/dev/gpiochip0", BLK_PIN, GPIO_DIR_OUT);

	// Checking for errors
	if (init_dc == 0 && init_rst == 0 && init_blk == 0) {
			printf("init() successful!\n");
			return 0;
	} else {
			printf("Init error!\n init_dc: %i\n init_rst: %i\n init_blk: %i\n", init_dc, init_rst, init_blk);
			return 1;
	}
}

bool startup(void) {
	// Initialise ('start up') the device according to the doc

	// reset display
	if (RSTToggle(false)) return 1;
	usleep(10000);
	if (RSTToggle(true)) return 1;
	usleep(120000);

	// turn on backlight
	if (BLKToggle(true)) return 1;

	// send 'SleepOut' command (has no effect if hasn't been in sleep previously - safety measure)
	if (DCToggle(false)) return 1;
	BYTE SleepOut = 0x11;
	if (transfer_spi1(SleepOut)) return 1;
	usleep(120*1000);

	// Memory Access Control
	
	// main goal is to rotate screen by 90 degrees,
	// but also set things like BGR or RGB and refresh direction
	if (DCToggle(false)) return 1;;
	BYTE MADCTL = 0x36;
	if (transfer_spi1(MADCTL)) return 1;

	if (DCToggle(true)) return 1;
	// 00100000 RGB
	BYTE MADCTL_value = 0x20;
	if (transfer_spi1(MADCTL_value)) return 1;


	// Pixel Format Set

	// command (signaling the fact that Pixel Format Set is about to be set)
	if (DCToggle(false)) return 1;
	BYTE PIXSet = 0x3A;
	if (transfer_spi1(PIXSet)) return 1;

	// Pixel Format: 18 bits / pixel on both RGB and MCU interfaces
	if (DCToggle(true)) return 1;
	BYTE PIXType = 0x66;
	if (transfer_spi1(PIXType)) return 1;

	// send 'ScreenOn' command
	if (DCToggle(false)) return 1;
	BYTE ScreenOn = 0x29;
	if (transfer_spi1(ScreenOn)) return 1;


	// Initialise the screen's data array (the one that's in ram) with white
	for (int a = 0; a < ScreenHeight; a++) {
		for (int b = 0; b < ScreenWidth; b++) {
			data[a][b] = 0;
		}
	}

	printf("startup() successful!\n");
	return 0;
}

bool shutdown(void) {
	// Safely shut down the device according to manual
	if (BLKToggle(false)) return 1;

	// send 'ScreenOff' command
	if (DCToggle(false)) return 1;
	BYTE ScreenOff = 0x28;
	if (transfer_spi1(ScreenOff)) return 1;
	if (DCToggle(true)) return 1;

	gpio_close(DC);  gpio_free(DC);
	gpio_close(RST); gpio_free(RST);
	gpio_close(BLK); gpio_free(BLK);
	spi_close(SPI); spi_free(SPI);

	return 0;
}

bool SetCoordinates(uint16_t MinX, uint16_t MinY, uint16_t MaxX, uint16_t MaxY) {
	// Pushes targeted coordinates to the display
	// format: uint8_t data[4] = {start_high, start_low; end_high, end_low}

	BYTE colData[4];
	BYTE pageData[4];
	BYTE LOW; BYTE HIGH;

	// Column address set (X)

	if (DCToggle(false)) return 1;
	BYTE CASet = 0x2A;
	if (transfer_spi1(CASet)) return 1;

	if (DCToggle(true)) return 1;
	LOW = MinX & 0xFF; HIGH = MinX >> 8;
	colData[0] = HIGH; colData[1] = LOW;

	LOW = MaxX & 0xFF; HIGH = MaxX >> 8;
	colData[2] = HIGH; colData[3] = LOW;
	
	spi_transfer(SPI, colData, NULL, sizeof(colData));

	// Page address set (Y)

	if (DCToggle(false)) return 1;
	BYTE PASet = 0x2B;
	if (transfer_spi1(PASet)) return 1;

	if (DCToggle(true)) return 1;
	LOW = MinY & 0xFF; HIGH = MinY >> 8;
	pageData[0] = HIGH; pageData[1] = LOW;

	LOW = MaxY & 0xFF; HIGH = MaxY >> 8;
	pageData[2] = HIGH; pageData[3] = LOW;
	
	spi_transfer(SPI, pageData, NULL, sizeof(pageData));
	
	return 0;
}

bool FillWithWhite(void) {
	// Fill the screen with white
	uint16_t MinX = 0; uint16_t MinY = 0;
	uint16_t MaxX = ScreenWidth; uint16_t MaxY = ScreenHeight;
	if (SetCoordinates(MinX, MinY, (MaxX-1), (MaxY-1))) {
		printf("Problem in SetCoordinates()!\n");
		return 1;
	}

	if (SendImageDataPrep()) return 1;
	const BYTE testp[2] = { 0xF8, 0x00};
	for (int a = 0; a < ScreenHeight; a++) {
		for (int b = 0; b < ScreenWidth; b++) {
			spi_transfer(SPI, testp, NULL, 2);
		}
	}
	
	return 0;
}