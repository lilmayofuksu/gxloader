
/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology, Inc. All Rights Reserved
  Proprietary and Confidential
 *****************************************/
#include "board-common.h"

char logo_partition_name[20] = PARTITION_LOGO;
char logo_file_name[20] = "gxlogo.jpg";
enum cvbs_mode_enum g_cvbs_mode = G_NTSC_M;
enum ypbpr_hdmi_mode_enum g_ypbpr_hdmi_mode = G_YPBPR_HDMI_1080P_60HZ;

/*
 * 8M SPI-FLASH
 */
struct partition_info default_partition [] = {
#if 0
	{
		.name = "BOOT",
		.total_size = 64 * K,
		.start_addr = AUTO,
	},
	{
		.name = "LOGO",
		.total_size = 0x50000,
		.start_addr = 0x10000,
	},	
	{
		.name = "KERNEL",
		.total_size = 3 * M,
		.start_addr = 0x80000,
	},
	{
		.name = "USER",
		.total_size = 5 * M,
		.start_addr = 0x220000,
	},
	{
		.name = "DATA",
		.total_size = 1 * M - 128 * K,
		.start_addr = AUTO,
	},
#endif
	{
		.name = "",
	}
};

/* denali phase adjust */
unsigned char DENALI_PHASE_ADJUST[6] __attribute__((section(".sram"))) = {
	0x6d,
	0x13,
	0x6d,
	0x13,
	0x61,
	0x61,
};

void __attribute__((section(".reset_patch"))) sdram_reset_patch_s(void)
{
#if 0
        //GPIO 45 to control ddr reset
     	*(volatile unsigned int*)0x0030a144 |= (1 << (45-32));
	*(volatile unsigned int*)0x0030a148 &= ~(1 << 17);
	*(volatile unsigned int*)0x00306000 |= (1 << (45-32));
	*(volatile unsigned int*)0x0030600c |= (1 << (45-32));
#endif
	return;
}

void __attribute__((section(".reset_patch"))) sdram_reset_patch_e(void)
{
#if 0
	//GPIO 45
	*(volatile unsigned int*)0x00306008 |= (1 << (45-32));
#endif
	return;
}

void flash_switch_patch(int flag)
{
#if 0
	switch(flag){
#ifdef CONFIG_ENABLE_SFLASH
		case 0:		//switch to spi nor flash
			*(volatile unsigned int*)0xa030600c |= (1 << (50 - 32));	//gpio 50
			break;
#endif
#ifdef CONFIG_ENABLE_SPINAND
		case 1:		//switch to spi nand flash
			*(volatile unsigned int*)0xa0306008 |= (1 << (50 - 32));	//gpio 50
			break;
#endif
#ifdef CONFIG_ENABLE_NANDFLASH
		case 2:		//switch to normal nand flash
			break;
#endif
		default:
			break;
	}
#endif
}

/* NRE PING MULTIPLEX TABLE*/
struct mulpin_config_s mulpin_table[] = {
	{4, 0, 44, MULPIN_INVALID_VALUE, 0},
	{5, 1, 45, MULPIN_INVALID_VALUE, 0},
	{6, 2, 46, MULPIN_INVALID_VALUE, 0},
	{7, 3, 47, MULPIN_INVALID_VALUE, 0},
	{8, 4, 48, MULPIN_INVALID_VALUE, 0},
	{26, 5, 32, 64, 1},
	{27, 6, 33, 65, 0},
	{28, 7, 34, 66, 1},
	{29, 8, 35, 67, 1},
	{31, 9, 36, 68, 0},
	{32, 10, 37, 69, 1},
	{33, 11, 38, MULPIN_INVALID_VALUE, 0},
	{34, 12, 39, MULPIN_INVALID_VALUE, 0},
	{35, 13, 40, MULPIN_INVALID_VALUE, 0},
	{54, 14, 51, MULPIN_INVALID_VALUE, 0},
	{55, 15, 52, MULPIN_INVALID_VALUE, 0},
	{56, 16, 41, MULPIN_INVALID_VALUE, 0},
	{57, 17, 42, MULPIN_INVALID_VALUE, 0},
	{126, 18, 49, MULPIN_INVALID_VALUE, 0},
	{127, 19, 50, MULPIN_INVALID_VALUE, 0},
	{128, 20, 43, MULPIN_INVALID_VALUE, 0},

	{0xffff, ARRAY_END_FLAG, ARRAY_END_FLAG, ARRAY_END_FLAG, ARRAY_END_FLAG}
};

struct gpio_entry_bootloader g_gpio_table[] = {
	{3, 5, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW},
	{5, 10, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},

	{ARRAY_END_FLAG, ARRAY_END_FLAG, 0, 0, 0}
};

int board_init(void)
{
	gpio_init();
	mulpin_init();
	return 0;
}

int board_check_upgrade(void)
{
	return -1;
}
