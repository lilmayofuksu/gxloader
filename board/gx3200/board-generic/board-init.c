
/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology, Inc. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#include "stdio.h"
#include "io.h"
#include "util.h"
#include "string.h"
#include "config.h"
#include <gx_api.h>
#include <gx3200_gpio.h>
#include "partition.h"

char logo_partition_name[20] = PARTITION_LOGO;
char logo_file_name[20] = "gxlogo.jpg";
enum cvbs_mode_enum g_cvbs_mode = G_PAL;
enum ypbpr_hdmi_mode_enum g_ypbpr_hdmi_mode = G_YPBPR_HDMI_1080I_50HZ;

struct partition_info default_partition [] = {
	{
		.name = "loader",
		.total_size = 64 * K,
		.start_addr = AUTO,
	},
	{
		.name = "kernel",
		.total_size = 3 * M,
		.start_addr = 0x100000,
	},
	{
		.name = "rootfs",
		.total_size = 3 * M,
		.start_addr = AUTO,
	},
	{
		.name = "datafs",
		.total_size = 128 * 1024,
		.start_addr = AUTO,
	},
	{
		.name = "",
	}
};

struct gpio_entry_bootloader g_gpio_table[] = {
	{9 ,  1, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{10,  0, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{11,  3, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW },
	{12, 12, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW },
};

#define GX_GPIO_TABLE_OFFSET        0x1c00 /* 7KB~8KB */

void gpio_init(void)
{
	unsigned int i 				= 0;
	unsigned int offs 			= 0;		/* 0~31 */
	unsigned int entry_num 		= 0;
	volatile struct gpio_register *gx_gpio_register = NULL;
	struct gpio_table_header* sram_gpio_table_header 	= 
		(struct gpio_table_header*)(SRAMBASE + GX_GPIO_TABLE_OFFSET);
	struct gpio_entry_sram* sram_entry 			= 
		(struct gpio_entry_sram*)(SRAMBASE + GX_GPIO_TABLE_OFFSET + sizeof(struct gpio_table_header));

	entry_num = sizeof(g_gpio_table) / sizeof(struct gpio_entry_bootloader);

	/* initialize the header for later use */
	sram_gpio_table_header->valid 			= 1;
	sram_gpio_table_header->chip_type 		= 0x3201;
	sram_gpio_table_header->entry_num 		= entry_num;

	/* flush all gpios as input/no irq/low level irq/no inverse mode, clearing all possible interrupts */
	for (i = 0; i < 3; i++)
	{
		switch(i){
			case 0:
				gx_gpio_register = (volatile struct gpio_register*)(REG_BASE_gpio1);
				break;
			case 1:
				gx_gpio_register = (volatile struct gpio_register*)(REG_BASE_gpio2);
				break;
			case 2:
				gx_gpio_register = (volatile struct gpio_register*)(REG_BASE_gpio3);
				break;
			default:
				break;
		}
		gx_gpio_register->rGPIO_EPDDR = 0;
		gx_gpio_register->rGPIO_EPDR  = 0;
		gx_gpio_register->rGPIO_EPFER = 0;
		gx_gpio_register->rGPIO_EPFR  = gx_gpio_register->rGPIO_EPFR;
		gx_gpio_register->rGPIO_EPPAR = 0;
		gx_gpio_register->rGPIO_EPINV = 0;
		gx_gpio_register->rGPIO_EPODR = 0;
	}

	for (i = 0; i < entry_num; i++)
	{ 
		/* copy info into sram */
		sram_entry[i].vir_gpio = g_gpio_table[i].vir_gpio;
		sram_entry[i].phy_gpio = g_gpio_table[i].phy_gpio;

		/* initialize gpio */
		if (!g_gpio_table[i].config_valid)
			continue;

		if (g_gpio_table[i].phy_gpio < 32) {
			gx_gpio_register = (volatile struct gpio_register*)(REG_BASE_gpio1);
			offs = g_gpio_table[i].phy_gpio;
		} else if(g_gpio_table[i].phy_gpio < 64) {
			gx_gpio_register = (volatile struct gpio_register*)(REG_BASE_gpio2);
			offs = g_gpio_table[i].phy_gpio - 32;
		} else if(g_gpio_table[i].phy_gpio < 96) {
			gx_gpio_register = (volatile struct gpio_register*)(REG_BASE_gpio3);
			offs = g_gpio_table[i].phy_gpio - 64;
		} else
			printf("file(%s) line(%d):gpio parameters error.\n", __FILE__, __LINE__);

		if (g_gpio_table[i].io_mode)
		{
			gx_gpio_register->rGPIO_EPDDR |= 1 << offs;
			if (g_gpio_table[i].io_mode)
				gx_gpio_register->rGPIO_EPBSET = 1 << offs;
			else
				gx_gpio_register->rGPIO_EPBCLR = 1 << offs;
		}
	}
}

static void gxpin_init(void)
{
	/*********the definitions of the pinmux for the ARM*************/
#ifdef CONFIG_ENABLE_SFLASH 
	*(volatile unsigned long*)REG_PINMUX_PORTC &= ~(3<<16);
	*(volatile unsigned long*)REG_PINMUX_PORTC |= (1<<16);
#endif

#ifdef CONFIG_ENABLE_NANDFLASH
	*(volatile unsigned long*)REG_PINMUX_PORTC &= ~(3<<16);
#endif
	*(volatile unsigned long*)REG_PINMUX_PORTB |= (1 << 9);

    /*scart gpio config
     *64 65 67 76
     * */
	*(volatile unsigned long*)REG_PINMUX_PORTB &= ~(3<<8);
	*(volatile unsigned long*)REG_PINMUX_PORTB |= (1<<8);
}

void board_init(void)
{
	gxpin_init();
	gpio_init();
}

/* add for compile */
void flash_switch_patch(int flag)
{
	return;
}
