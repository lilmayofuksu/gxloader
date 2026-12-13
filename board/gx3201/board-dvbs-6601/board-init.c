
/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology, Inc. All Rights Reserved
  Proprietary and Confidential
 *****************************************/
#include "board-common.h"

char logo_partition_name[20] = PARTITION_LOGO;
char logo_file_name[20] = "gxlogo.jpg";
enum cvbs_mode_enum g_cvbs_mode = G_PAL;
enum ypbpr_hdmi_mode_enum g_ypbpr_hdmi_mode = G_YPBPR_HDMI_1080I_50HZ;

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
	{_BOTTOM_,  74,  3, MULPIN_INVALID_VALUE, 0},
	{_BOTTOM_,  75,  4, MULPIN_INVALID_VALUE, 0},
	{_BOTTOM_,  76,  5, MULPIN_INVALID_VALUE, 0},
	{_BOTTOM_,  77,  6, MULPIN_INVALID_VALUE, 0},
	{_BOTTOM_,  78,  7, MULPIN_INVALID_VALUE, 0},
	{_BOTTOM_, 101,  8, 77, 0},
	{_BOTTOM_, 102,  MULPIN_INVALID_VALUE, 77, 0},
	{_BOTTOM_, 104,  MULPIN_INVALID_VALUE, 77, 0},

	{ _RIGHT_,   1,  MULPIN_INVALID_VALUE, 77, 0},
	{ _RIGHT_,   3,  MULPIN_INVALID_VALUE, 77, 0},
	{ _RIGHT_,   5,  9, 77, 0},
	{ _RIGHT_,   7, 10, MULPIN_INVALID_VALUE, 1},//LOCK
	{ _RIGHT_,   8, 11, MULPIN_INVALID_VALUE, 1},//mute
	{ _RIGHT_,  10, 12, MULPIN_INVALID_VALUE, 1},//software
	{ _RIGHT_,  11, 13, MULPIN_INVALID_VALUE,1},//   LNB  1 Õý³£0 ¶ÌÂ·
	{ _RIGHT_,  12, 14, MULPIN_INVALID_VALUE, 1},//   3V-5V
	{ _RIGHT_,  21, 63, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  22, 19, 64, 0},
	{ _RIGHT_,  23, 20, 64, 0},
	{ _RIGHT_,  24, 21, 64, 0},
	{ _RIGHT_,  25, 22, 64, 0},
	{ _RIGHT_,  26, 23, 64, 0},
	{ _RIGHT_,  27, 24, 65, 0},
	{ _RIGHT_,  29, 25, 66, 0},
	{ _RIGHT_,  30, 26, 75, 0},
	{ _RIGHT_,  31, 27, 75, 0},
	{ _RIGHT_,  39, 28, 76, 0},
	{ _RIGHT_,  40, 29, 76, 0},
	{ _RIGHT_,  41, 30, 76, 0},
	{ _RIGHT_,  42, 31, 76, 0},
	{ _RIGHT_,  44, 32, 76, 0},
	{ _RIGHT_,  45, 33, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  46, 34, 73, 0},
	{ _RIGHT_,  47, 35, 73, 0},
	{ _RIGHT_,  48, 36, 73, 0},
	{ _RIGHT_,  49, 37, 73, 0},
	{ _RIGHT_,  62, 38, 68, 0},
	{ _RIGHT_,  63, 39, 68, 0},
	{ _RIGHT_,  64, 40, 68, 0},
	{ _RIGHT_,  65, 41, 68, 0},
	{ _RIGHT_,  66, 42, 68, 0},
	{ _RIGHT_,  67, 43, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  68, 15, 69, 0},
	{ _RIGHT_,  69, 16, 69, 0},
	{ _RIGHT_,  70, 17, 70, 0},
	{ _RIGHT_,  71, 18, 70, 0},
	{ _RIGHT_,  72, 44, 80, 0},
	{ _RIGHT_,  73, 45, 81, 0},
	{ _RIGHT_,  74, 78, 71, 0},
	{ _RIGHT_,  75, 78, 71, 0},
	{ _RIGHT_,  76, 46, 79, 0},

	{   _TOP_,  80, 47, MULPIN_INVALID_VALUE, 0},
	{   _TOP_,  81, 48, MULPIN_INVALID_VALUE, 0},
	{   _TOP_,  82, 49, MULPIN_INVALID_VALUE, 0},
	{   _TOP_,  83, 50, MULPIN_INVALID_VALUE, 0},
	{   _TOP_,  84, 51, 72, 0},
	{   _TOP_,  85, 52, 72, 0},
	{   _TOP_,  86, 53, 72, 0},

	{  _LEFT_,   1, 54, 72, 0},
	{  _LEFT_,   2, 55, 72, 0},
	{  _LEFT_,   3, 75, 72, 0},
	{  _LEFT_,   4, 75, 72, 0},
	{  _LEFT_,   5, 75, 72, 0},
	{  _LEFT_,   6, 75, 72, 0},
	{  _LEFT_,  12, 75, MULPIN_INVALID_VALUE, 0},
	{  _LEFT_,  13, 75, MULPIN_INVALID_VALUE, 0},
	{  _LEFT_,  14, 75, 74, 0},
	{  _LEFT_,  15, 75, 74, 0},
	{  _LEFT_,  16, 75, 74, 0},
	{  _LEFT_,  18, 75, 74, 0},
	{  _LEFT_,  19, 75, 74, 0},
	{  _LEFT_,  20, 75, 74, 0},
	{  _LEFT_,  21, 75, 74, 0},

	{ARRAY_END_FLAG, ARRAY_END_FLAG, ARRAY_END_FLAG, ARRAY_END_FLAG, ARRAY_END_FLAG}
};

struct gpio_entry_bootloader g_gpio_table[] = {
/*	{9 ,  1, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{10,  0, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{11,  3, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW },
	{12, 12, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW },*/
	{10, 19, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{11, 11, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{12, 20, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW},
	{13, 13, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{14, 14, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW},

	{ARRAY_END_FLAG, ARRAY_END_FLAG, 0, 0, 0}
};

/* Board specific initialization routine */
int board_init(void)
{
	*(volatile unsigned int*)0xa4900088 |= 1<<0; //av sel
	*(volatile unsigned int*)0xa4900084 = 0x11; //video adc powerdown control

	mulpin_init();
	gpio_init();
	return 0;
}

