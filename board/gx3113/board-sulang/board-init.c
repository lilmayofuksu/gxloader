
/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology, Inc. All Rights Reserved
  Proprietary and Confidential
 *****************************************/
#include "stdio.h"
#include "string.h"

#include "io.h"
#include "config.h"
#include <gx_api.h>
#include <gx3113_gpio.h>

extern void irr_poll(void);
extern int irr_read(void *buffer, unsigned int *len);

struct gpio_entry_bootloader g_gpio_table[] = {
    // KD1 C25
    {0, GX_GPIO_GROUPC, 25, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_INPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // KD2 B7
    {1, GX_GPIO_GROUPB, 7, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_INPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // LED1 B5
    {2, GX_GPIO_GROUPB, 5, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // LED2 C21
    {3, GX_GPIO_GROUPC, 21, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // LED3 C22
    {4, GX_GPIO_GROUPC, 22, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // LED4 B6
    {5, GX_GPIO_GROUPB, 6, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // CLOCK C24
    {6, GX_GPIO_GROUPC, 24, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    // DATA C23
    {7, GX_GPIO_GROUPC, 23, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_HIGH, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
    {8, GX_GPIO_GROUPA, 20, GX_GPIO_CONFIG_VALID, GX_GPIO_IRQ_DISABLED, 
        GX_GPIO_OUTPUT, GX_GPIO_LOW, GX_GPIO_NOINVERSE, GX_GPIO_INTMODE_LOWLEVEL},
};

#define GX_GPIO_TABLE_OFFSET        0x1c00 /* 7KB~8KB */
void gpio_init(void)
{
    unsigned int g_gpio_entry_number = 0;
    unsigned int i = 0;
    unsigned int gpio_pin      = 0;    /* 0~31 */
    unsigned int gpio_group    = 0;    /* A: 0, B: 1, C: 2 */

    struct gpio_table_header* sram_gpio_table_header = (struct gpio_table_header*)(GX_PA_SRAM_BASE+GX_GPIO_TABLE_OFFSET);
    struct gpio_entry_sram* sram_entry = (struct gpio_entry_sram*)
        (GX_PA_SRAM_BASE + GX_GPIO_TABLE_OFFSET + sizeof(struct gpio_table_header));
    volatile struct gpio_register* gx_gpio_register[3];
    
    g_gpio_entry_number = sizeof(g_gpio_table)/sizeof(struct gpio_entry_bootloader);

    gx_gpio_register[0] = (volatile struct gpio_register*)(REG_BASE_gpio1);
	gx_gpio_register[1] = (volatile struct gpio_register*)(REG_BASE_gpio2);
	gx_gpio_register[2] = (volatile struct gpio_register*)(REG_BASE_gpio3);

	/* initialize the header for later use */
	sram_gpio_table_header->valid = 1;
	sram_gpio_table_header->chip_type = 0x3110;
	sram_gpio_table_header->gpio_entry_number = g_gpio_entry_number;

	//printf("PINMUXA: %08x\n", *(volatile unsigned long*)0x50a138);
	//printf("PINMUXB: %08x\n", *(volatile unsigned long*)0x50a134);
	//printf("PINMUXC: %08x\n", *(volatile unsigned long*)0x50a130);
	/* first, flush all gpios as input/no irq/low level irq/no inverse mode */
	/* clearing all possible interrupts */
	for (i=0; i<3; ++i)
	{
		gx_gpio_register[i]->rGPIO_EPDDR = 0;
		gx_gpio_register[i]->rGPIO_EPDR  = 0;
		gx_gpio_register[i]->rGPIO_EPFER = 0;
		gx_gpio_register[i]->rGPIO_EPFR  = gx_gpio_register[i]->rGPIO_EPFR;
		gx_gpio_register[i]->rGPIO_EPPAR = 0;
		gx_gpio_register[i]->rGPIO_EPINV = 0;
		gx_gpio_register[i]->rGPIO_EPODR = 0;
	}

	for (i=0; i<g_gpio_entry_number; ++i)
	{
		/* initialize those entries in the sram */
		sram_entry[i].gpio      = g_gpio_table[i].gpio;
		sram_entry[i].group     = g_gpio_table[i].group;
		sram_entry[i].hw_gpio   = g_gpio_table[i].hw_gpio;

		/* initialize all gpios */
		if (!g_gpio_table[i].config_valid)
			continue;

		gpio_group  = g_gpio_table[i].group;
		gpio_pin    = g_gpio_table[i].hw_gpio;

		if (g_gpio_table[i].irq_enabled)
		{
			gx_gpio_register[gpio_group]->rGPIO_EPFER |= 1<<gpio_pin;
			gx_gpio_register[gpio_group]->rGPIO_EPPAR |= g_gpio_table[i].irq_trigger_mode<<(gpio_pin<<1);
		}

		//printf("----gpio: %d, group: %d, hw_gpio: %d\n", sram_entry[i].gpio, gpio_group, gpio_pin);
		if (g_gpio_table[i].output_mode)
		{
			gx_gpio_register[gpio_group]->rGPIO_EPDDR |= 1<<gpio_pin;
			if (g_gpio_table[i].output_high)
				gx_gpio_register[gpio_group]->rGPIO_EPDR |= 1<<gpio_pin;
		}
		//printf("EPDDR: %08x, EPDR: %08x\n", gx_gpio_register[gpio_group]->rGPIO_EPDDR, gx_gpio_register[gpio_group]->rGPIO_EPDR);

		if (g_gpio_table[i].inverse)
			gx_gpio_register[gpio_group]->rGPIO_EPINV |= 1<<gpio_pin;
	}
}

static int gxirr_poll(void)
{
	unsigned int ret = 1;
	unsigned int len = 4;
	unsigned short syscode = 0;
	unsigned int code;
	unsigned short syscode_reverse = 0;
	unsigned short usrcode = 0;
	unsigned short usrcode_reverse = 0;
	irr_poll();
	ret = irr_read(&code, &len);
	if(ret)
	{}
	else
	{
		syscode = (code >> 24) & 0xff;
		syscode_reverse = (code >> 16) & 0xff;
		usrcode = (code >> 8) & 0xff;
		usrcode_reverse = (code)  & 0xff;
		if( 0xaf==usrcode)
			return 0;

	}
	printf("buffer = %x\r\n",usrcode);
	return -1;
	/*
	do{
		ret = irr_read(buffer, &len);
	}while(ret);

	printf("buffer = %x\r\n",*(unsigned int*)buffer);
	*/
}

int gxirr_start(void)
{
	unsigned int i = 20;
	printf("please press keyboard\r\n");
	do
	{
		mdelay(150);
        if(!gxirr_poll())
		return 0;
    //}while(1);
    }while(i--);

    return -1;
}

static void gxpin_init(void)
{
#if defined(CONFIG_ENABLE_NORFLASH)
    unsigned long reg = 0;
    reg = __raw_readl(REG_BASE_CHIPCONFIG + PIN_FUNCTION_FLASH);
    reg &= 0xffcff000;
    __raw_writel(reg, REG_BASE_CHIPCONFIG + PIN_FUNCTION_FLASH);
#elif defined(CONFIG_ENABLE_NANDFLASH)
    reg = *(volatile unsigned int *)REG_PINMUX_PORTC;
    reg &= ~((0x3 << 26)|(0x3 << 24)|(0x3 << 22)|(0x3 << 20));
    reg |= (0x1 << 26)|(0x1 << 24)|(0x0 << 22)|(0x0 << 20);
    *(volatile unsigned int *)REG_PINMUX_PORTC  = reg;
#endif

    /*********the definitions of the pinmux for the ARM*************/
#ifdef CONFIG_ENABLE_I2C2
    *(volatile unsigned long*)REG_PINMUX_PORTC &= ~(0xf<<22);
#endif

#ifdef CONFIG_ENABLE_SMARTCARD1
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<14);
#endif

#ifdef CONFIG_ENABLE_SMARTCARD2
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(0x3f<<8);
#endif

#ifdef CONFIG_ENABLE_NOR
    *(volatile unsigned long*)REG_PINMUX_PORTC &= ~0x3fffff;
#endif

#ifdef CONFIG_ENABLE_SPI1
    *(volatile unsigned long*)REG_PINMUX_PORTC &= ~(3<<4);
    *(volatile unsigned long*)REG_PINMUX_PORTC |= 2<<4;
    *(volatile unsigned long*)REG_PINMUX_PORTC &= ~(3<<20);
    *(volatile unsigned long*)REG_PINMUX_PORTC |= 1<<20;
#endif

#ifdef CONFIG_ENABLE_SPI2
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<6);
    *(volatile unsigned long*)REG_PINMUX_PORTB |= 2<<6;
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<24);
    *(volatile unsigned long*)REG_PINMUX_PORTB |= 1<<24;
#endif

#ifdef CONFIG_ENABLE_SPI3
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<8);
    *(volatile unsigned long*)REG_PINMUX_PORTB |= 2<<8;
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<22);
    *(volatile unsigned long*)REG_PINMUX_PORTB |= 1<<22;
#endif

#ifdef CONFIG_ENABLE_MMC1
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<16);
#endif

#ifdef CONFIG_ENABLE_MMC2
    *(volatile unsigned long*)REG_PINMUX_PORTC &= ~(0xf<<28);
#endif

#ifdef CONFIG_ENABLE_GBUS
    *(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<4);
    *(volatile unsigned long*)REG_PINMUX_PORTB |= 2<<4;
    *(volatile unsigned long*)REG_PINMUX_PORTC &= ~0xfffff;
    *(volatile unsigned long*)REG_PINMUX_PORTC |= 0x55555;
    *(volatile unsigned long*)REG_PINMUX_PORTA &= ~(3<<20);
    *(volatile unsigned long*)REG_PINMUX_PORTA |= 2<<20;
#endif

#ifdef CONFIG_ENABLE_NET
    *(volatile unsigned long*)REG_PINMUX_PORTA |= 0x0202aa80;
    /* APORT 31 as PHY reset pin */
    *(volatile unsigned long*)REG_PINMUX_PORTA |= 3<<22;
#endif
    /* 
     *aport 27 reset for phy, especially in GX3110
     */
#if 0
    *(volatile unsigned  long*)REG_PINMUX_PORTA |= 3<<20;
    //APORT27_set_IO
    *(volatile unsigned long*)0x507000 |= 1<<27;            //reset phy
    *(volatile unsigned long*)0x507004 &= ~(1<27);
    mdelay(500);
    *(volatile unsigned long*)0x507004 = 1<<27;
    *(volatile unsigned long*)0x0050a170 |= 7<<14;
    *(volatile unsigned long*)0x0050a1b0 = 0;
#endif

}

void board_init(void)
{
    gxpin_init();
#ifndef CONFIG_ENABLE_ATE
	gpio_init();
#endif
}

