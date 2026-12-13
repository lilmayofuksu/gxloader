
/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology, Inc. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

/*
 * hardware version: GX6602_DEMO_V1.2  2013.04.17
 * */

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
	{ _RIGHT_,   7, 10, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,   8, 11, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  10, 12, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  11, 13, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  12, 14, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  21, 63, MULPIN_INVALID_VALUE, 0},
	{ _RIGHT_,  22, 19, 64, 1}, //panel clk
	{ _RIGHT_,  23, 20, 64, 1}, //panel date
	{ _RIGHT_,  24, 21, 64, 1}, //lnb2
	{ _RIGHT_,  25, 22, 64, 1}, //lnb1
	{ _RIGHT_,  26, 23, 64, 1},
	{ _RIGHT_,  27, 24, 65, 1},
	{ _RIGHT_,  29, 25, 66, 1},
	{ _RIGHT_,  30, 26, 75, 1},
	{ _RIGHT_,  31, 27, 75, 1},//mute
	{ _RIGHT_,  39, 28, 76, 1},
	{ _RIGHT_,  40, 29, 76, 1},
	{ _RIGHT_,  41, 30, 76, 1},
	{ _RIGHT_,  42, 31, 76, 1},//reset tuner2 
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
	{ _RIGHT_,  68, 15, 69, 3},//i2c SDA2
	{ _RIGHT_,  69, 16, 69, 3},//i2c SCL2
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
	{   _TOP_,  84, 51, 72, 2},//network
	{   _TOP_,  85, 52, 72, 2},
	{   _TOP_,  86, 53, 72, 2},

	{  _LEFT_,   1, 54, 72, 2},
	{  _LEFT_,   2, 55, 72, 2},
	{  _LEFT_,   3, 75, 72, 2},
	{  _LEFT_,   4, 75, 72, 2},
	{  _LEFT_,   5, 75, 72, 2},
	{  _LEFT_,   6, 75, 72, 2},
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
   {0, 20, GX_GPIO_CONFIG_VALID, GX_GPIO_INPUT, GX_GPIO_LOW},
   {1, 19, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW},
   {3, 27, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW},
   {4, 21, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH}, //LNB2
   {5, 22, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH}, //LNB1
   {6, 31, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW}, //tuner rst
   {7, 28, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW}, //net rst
   {8, 29, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH}, //usb
   {9, 30, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH}, //usb
/*	{9 ,  1, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{10,  0, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_HIGH},
	{11,  3, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW },
	{12, 12, GX_GPIO_CONFIG_VALID, GX_GPIO_OUTPUT, GX_GPIO_LOW },*/
	{ARRAY_END_FLAG, ARRAY_END_FLAG, 0, 0, 0}
};

/* Board specific initialization routine */
int board_init(void)
{
    volatile unsigned int i;
    *(volatile unsigned int*)0xa4900088 |= 1<<0; //av sel
    *(volatile unsigned int*)0xa4900084 = 0x11; //video adc powerdown control

	mulpin_init();
	gpio_init();

    *(volatile unsigned int*)0xa0305008 = (1<<31);
    for(i = 0; i < 1000000; i++);
    *(volatile unsigned int*)0xa030500c = (1<<31);
    for(i = 0; i < 2000000; i++);
    *(volatile unsigned int*)0xa0305008 = (1<<31);
    *(volatile unsigned int*)0xa0305008 = (1<<28);
	return 0;
}

