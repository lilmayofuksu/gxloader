/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#ifndef __BOOTLOADER_GX3XXXAPI_H
#define __BOOTLOADER_GX3XXXAPI_H

//
// function prototypes
//

void arch_init(void);

// Clock
unsigned long gx_getclock(unsigned int);
unsigned int gx_getclockmhz(unsigned int);
void gx_setclockmhz(int clock);
char *gx_get_sdram_type(void);
unsigned int gx_get_sdram_freq(void);


// Delay
void udelay(unsigned int usec);
void mdelay(unsigned int msec);

// GPIO
#define GPIO_INPUT  0
#define GPIO_OUTPUT 1

int gx_gpio_read(int gpio);
void gx_gpio_write(int gpio, int data);
void gx_gpio_setdirection(int gpio, int dir);

#endif
