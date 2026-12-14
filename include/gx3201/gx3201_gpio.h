/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#ifndef __GX3201_GPIO_H__
#define __GX3201_OPIO_H__

enum {
	GX_GPIO_CONFIG_INVALID = 0,
	GX_GPIO_CONFIG_VALID
};

enum {
	GX_GPIO_INPUT = 0,
	GX_GPIO_OUTPUT
};

enum {
	GX_GPIO_LOW = 0,
	GX_GPIO_HIGH
};

struct gpio_register {
	unsigned long rGPIO_EPDDR;
	unsigned long rGPIO_EPDR;
	unsigned long rGPIO_EPBSET;
	unsigned long rGPIO_EPBCLR;
	unsigned long rGPIO_EPFER;
	unsigned long rGPIO_EPFR;
	unsigned long rGPIO_EPPAR;
	unsigned long rGPIO_EPINV;
	unsigned long rGPIO_EPODR;
};

/* GPIO entry in bootloader */
struct gpio_entry_bootloader {
	unsigned char vir_gpio;		/* gpio virtual number */
	unsigned char phy_gpio;		/* gpio physical number */
	unsigned char config_valid:1;
	unsigned char io_mode:1;	/* 0: input, 1: output */
	unsigned char output_value:1;	/* 0: low, 1: high (only for output mode) */
	unsigned char reserved:5;
	unsigned char reserverd2;
};

/* GPIO table header in SRAM */
struct gpio_table_header {
	unsigned char  valid;
	unsigned char  entry_num;
	unsigned short chip_type;
};

/* GPIO entry in SRAM */
struct gpio_entry_sram {
	unsigned char vir_gpio;		/* gpio virtual number */
	unsigned char phy_gpio;		/* gpio physical number */
	unsigned short reserved;
};

#define GPIO_SRAM_TABLE		0xa0102000
#define GPIO_SRAM_MAGIC		0x6770696F

struct gpio_sram_table {
	unsigned int magic;
	unsigned char valid;
	unsigned char entry_num;
	unsigned short reserved;
	struct gpio_entry_bootloader entry[0];
};

#endif

