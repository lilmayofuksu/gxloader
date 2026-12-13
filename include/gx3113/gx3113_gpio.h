/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#ifndef __GX3113_GPIO_H__
#define __GX3113_OPIO_H__
/* GPIO entry in bootloader */
struct gpio_entry_bootloader {
    unsigned char gpio; /* gpio logical number */
    unsigned char group;
    unsigned char hw_gpio; /* gpio physical number */
    unsigned char config_valid:1;
    unsigned char irq_enabled:1;
    unsigned char output_mode:1; /* 0: input, 1: output */
    unsigned char output_high:1; /* 0: low, 1: high (only for output mode) */
    unsigned char inverse:1; /* inverse mode for input/interrupt */
    unsigned char irq_trigger_mode:2; /* interrupt trigger mode */
};

/* GPIO entry in SRAM */
struct gpio_entry_sram {
    unsigned char gpio; /* gpio logical number */
    unsigned char group;
    unsigned char hw_gpio; /* gpio physical number */
    unsigned char reserved;
};


enum {
    GX_GPIO_CONFIG_INVALID = 0,
    GX_GPIO_CONFIG_VALID
};

enum {
    GX_GPIO_IRQ_DISABLED = 0,
    GX_GPIO_IRQ_ENABLED
};

enum {
    GX_GPIO_INPUT = 0,
    GX_GPIO_OUTPUT
};

enum {
    GX_GPIO_LOW = 0,
    GX_GPIO_HIGH
};

enum {
    GX_GPIO_NOINVERSE = 0,
    GX_GPIO_INVERSE
};

enum {
    GX_GPIO_GROUPA = 0,
    GX_GPIO_GROUPB,
    GX_GPIO_GROUPC
};

/* GPIO table header in SRAM */
struct gpio_table_header {
    unsigned char valid;
    unsigned char gpio_entry_number;
    unsigned short chip_type;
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

enum gx_gpio_int_triggermode {
    GX_GPIO_INTMODE_LOWLEVEL = 0,
    GX_GPIO_INTMODE_POSITIVE,
    GX_GPIO_INTMODE_NEGATIVE,
    GX_GPIO_INTMODE_DOUBLEEDGE,
    GX_GPIO_INTMODE_INVALID
};
#endif

