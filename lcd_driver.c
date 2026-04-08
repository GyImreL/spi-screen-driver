#include <unistd.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include "lcd_driver.h"

bool data[ScreenHeight][ScreenWidth];

int SPI;
int GPIO_fd;
struct gpiohandle_request GPIO_req;
struct gpiohandle_data GPIO_reqData;

bool spi_transfer(const int len, BYTE *command) {
	struct spi_ioc_transfer msg = {
		.tx_buf = (unsigned long)(uintptr_t) command,
		.rx_buf = 0,
		.len = len,
		.delay_usecs = 0,
		.speed_hz = 0,
		.bits_per_word = 0,
		.cs_change = 0
	};

	if (ioctl(SPI, SPI_IOC_MESSAGE(1), &msg) < 0) {
		printf("Problem in transfer_spi()\n%i\n", errno);
		return 1;
	} else {
		return 0;
	}
}

bool spi_SendPile(const int size, BYTE *data) {
	int tmp = 0;
	if (size >= 512) {
		int goal = (size / 512) * 512;
		for (; tmp < goal; tmp = tmp + 512) {
			if (spi_transfer(512, &data[tmp])) {
				printf("Problem inside spi_SendPile with spi_transfer!\n");
				return 1;
			}
		}
	}
	if (tmp != size) {
		if (spi_transfer((size-tmp), &data[tmp])) {
			printf("Problem inside spi_SendPile with spi_transfer!\n");
			return 1;
		}
	}
	return 0;
}

bool GPIO_SetState(const enum GPIO_methods method, const bool state) {
	// DC data/command; RST reset; BLK backlight
	if (method < 0 || method > 2) {
		printf("GPIO_SetState(%i, %i) method not allowed!\n", method, state);
		return 1;
	}
	GPIO_reqData.values[method] = state;
	if (ioctl(GPIO_req.fd, GPIOHANDLE_SET_LINE_VALUES_IOCTL, &GPIO_reqData) < 0) {
		printf("Problem in GPIO_SetState() with IOCTL(GPIOHANDLE_SET_LINE_VALUES_IOCTL)!\n%i\n", errno);
		return 1;
	}

	return 0;
}


bool init(void) {
	// initialise the handles

	if ((SPI = open(SPI_path, O_RDWR)) < 0) {
		printf("Problem in init! open(%s, O_RDWR)\n%i\n", SPI_path, errno);
		return 1;
	}

	if ((GPIO_fd = open(GPIO_path, O_RDWR)) < 0) {
		printf("Problem in init! open(%s, O_RDWR)\n%i\n", GPIO_path, errno);
		return 1;
	}

	GPIO_req = (struct gpiohandle_request) {
		.lineoffsets = {DC_PIN, RST_PIN, BLK_PIN},
		.flags = GPIOHANDLE_REQUEST_OUTPUT,
		.lines = 3
	};

	GPIO_reqData = (struct gpiohandle_data) {
		.values = {0, 0, 0}
	};

	if (ioctl(GPIO_fd, GPIO_GET_LINEHANDLE_IOCTL, &GPIO_req) < 0) {
		printf("Problem in init() with IOCTL(GPIO_GET_LINEHANDLE_IOCTL)\n%i\n", errno);
		return 1;
	}

	return 0;
}

bool startup(void) {
	// Initialise ('start up') the device according to the doc

	// set up SPI modes and configs

	uint8_t buf8;

	buf8 = SPI_mode;
	if (ioctl(SPI, SPI_IOC_WR_MODE, &buf8) < 0) {
		printf("Problem in startup()\nioctl(SPI, SPI_IOC_WR_MODE, %i)\n%i", buf8, errno);
		return 1;
	}

	buf8 = 8;
	if (ioctl(SPI, SPI_IOC_WR_BITS_PER_WORD, &buf8) < 0) {
		printf("Problem in startup()\nioctl(SPI, SPI_IOC_WR_BITS_PER_WORD, %i)\n%i", buf8, errno);
		return 1;
	}

	uint32_t buf32 = SPI_speed;
	if (ioctl(SPI, SPI_IOC_WR_MAX_SPEED_HZ, &buf32) < 0) {
		printf("Problem in startup()\nioctl(SPI, SPI_IOC_WR_MAX_SPEED_HZ, %i)\n%i", buf32, errno);
		return 1;
	}

	buf8 = LSB_or_MSB;
	if (ioctl(SPI, SPI_IOC_WR_LSB_FIRST, &buf8) < 0) {
		printf("Problem in startup()\nioctl(SPI, SPI_IOC_WR_LSB_FIRST, %i)\n%i", buf8, errno);
		return 1;
	}

	// reset display
	if (GPIO_SetState(GPIO_RST, false)) return 1;
	usleep(10000);
	if (GPIO_SetState(GPIO_RST, true)) return 1;
	usleep(120000);

	// turn on backlight
	if (GPIO_SetState(GPIO_BLK, true)) return 1;

	// send 'SleepOut' command (has no effect if hasn't been in sleep previously - safety measure)
	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE SleepOut = 0x11;
	if (spi_transfer(1, &SleepOut)) return 1;
	usleep(120*1000);

	// Memory Access Control
	
	// main goal is to rotate screen by 90 degrees,
	// but also set things like BGR or RGB and refresh direction
	if (GPIO_SetState(GPIO_DC, false)) return 1;;
	BYTE MADCTL = 0x36;
	if (spi_transfer(1, &MADCTL)) return 1;

	if (GPIO_SetState(GPIO_DC, true)) return 1;
	// 00101000
	BYTE MADCTL_value = 0x28;
	if (spi_transfer(1, &MADCTL_value)) return 1;


	// Pixel Format Set

	// command (signaling the fact that Pixel Format Set is about to be set)
	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE PIXSet = 0x3A;
	if (spi_transfer(1, &PIXSet)) return 1;

	// Pixel Format: 18 bits / pixel on both RGB and MCU interfaces
	if (GPIO_SetState(GPIO_DC, true)) return 1;
	BYTE PIXType = 0x66;
	if (spi_transfer(1, &PIXType)) return 1;

	// send 'ScreenOn' command
	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE ScreenOn = 0x29;
	if (spi_transfer(1, &ScreenOn)) return 1;


	// Initialise the screen's data array (the one that's in ram) with white
	for (int a = 0; a < ScreenHeight; a++) {
		for (int b = 0; b < ScreenWidth; b++) {
			data[a][b] = 0;
		}
	}

	#ifdef DEBUG_main
		printf("startup() successful!\n");
	#endif
	return 0;
}

bool SendImageDataPrep(void) {
	// this function lets the screen know that image data is about to be sent
	// has to be after SetCoordinates()!
	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE RAMWRSet = 0x2C;
	if (spi_transfer(1, &RAMWRSet)) return 1;

	if (GPIO_SetState(GPIO_DC, true)) return 1;

	return 0;
}

bool SetCoordinates(uint16_t MinX, uint16_t MinY, uint16_t MaxX, uint16_t MaxY) {
	// Pushes targeted coordinates to the display
	// format: uint8_t data[4] = {start_high, start_low; end_high, end_low}

	BYTE colData[4];
	BYTE pageData[4];
	BYTE LOW; BYTE HIGH;

	// Column address set (X)

	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE CASet = 0x2A;
	if (spi_transfer(1, &CASet)) return 1;

	if (GPIO_SetState(GPIO_DC, true)) return 1;
	LOW = MinX & 0xFF; HIGH = MinX >> 8;
	colData[0] = HIGH; colData[1] = LOW;

	LOW = MaxX & 0xFF; HIGH = MaxX >> 8;
	colData[2] = HIGH; colData[3] = LOW;
	
	spi_transfer(4, colData);

	// Page address set (Y)

	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE PASet = 0x2B;
	if (spi_transfer(1, &PASet)) return 1;

	if (GPIO_SetState(GPIO_DC, true)) return 1;
	LOW = MinY & 0xFF; HIGH = MinY >> 8;
	pageData[0] = HIGH; pageData[1] = LOW;

	LOW = MaxY & 0xFF; HIGH = MaxY >> 8;
	pageData[2] = HIGH; pageData[3] = LOW;
	
	spi_transfer(4, pageData);
	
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
	BYTE pixels[3] = {0x00, 0x00, 0xFC};
	BYTE flipped[3];
	flipped[0] = ~pixels[0];
	flipped[1] = ~pixels[1];
	flipped[2] = ~pixels[2];
	for (int a = 0; a < ScreenHeight; a++) {
		for (int b = 0; b < ScreenWidth; b++) {
			spi_transfer(3, flipped);
		}
	}

	/*
	BYTE *filled = malloc(ScreenHeight*ScreenWidth*3);
	for (int a = 0; a < (ScreenHeight*ScreenWidth*3); a++) {
		filled[a] = 0x00;
	}
	spi_SendPile((ScreenHeight*ScreenWidth*3), filled);
	free(filled);*/

	
	return 0;
}


bool shutdown(void) {
	// Safely shut down the device according to manual
	if (GPIO_SetState(GPIO_BLK, false)) return 1;

	// send 'ScreenOff' command
	if (GPIO_SetState(GPIO_DC, false)) return 1;
	BYTE ScreenOff = 0x28;
	if (spi_transfer(1, &ScreenOff)) return 1;
	if (GPIO_SetState(GPIO_DC, true)) return 1;

	close(SPI);
	close(GPIO_fd);
	close(GPIO_req.fd);

	return 0;
}