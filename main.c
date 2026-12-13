/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

/* This file is part of the Nationalchip boot loader */

#include "stdio.h"
#include "string.h"

#include "util.h"
#include "flash.h"
#include "config.h"

#include "boot.h"
#include "gx_api.h"
#include "bootmenu.h"
#include "partition.h"
#include "rtc.h"
#include "serial.h"
#include "drivers/irr/irr.h"

#ifdef CONFIG_ENABLE_OTA
#include "gxota.h"
#endif

#ifdef CONFIG_ENABLE_NET
#include "common/net/net.h"
#endif

unsigned long dram_size = 0;

int loader_init(void)
{
	unsigned long heap_start = 0;
	unsigned long heap_end   = 0;
	int ret = 0;

	/****************************************************************
	 *
	 * +-------------+ <------- C000 0000 + DRAM_SIZE
	 * |             |
	 * |             | FREE BUFFER(4M FOR GX3200)
	 * |             |
	 * +-------------+ <-------
	 * |             | (INTERUPT VECTOR TABLE 1M AT TOP)
	 * |             |
	 * |             | VIDEO/AUDIO FRAME STACK
	 * |             |
	 * |             | (LOGO 1M AT BOTTOM)
	 * +-------------+ <-------
	 * |             |
	 * |             | HEAP AREA (malloc)   1/4 of DRAM_SIZE
	 * |             |
	 * +-------------+ <------- C000 XXXX
	 * |             |
	 * |             | STACK
	 * |             |
	 * +-------------+ <-------
	 * |             |
	 * |             | GXLOADER CODE
	 * |             |
	 * +-------------+ <-------
	 * |             |
	 * |             | FREE AREA FOR ECOS KERNEL/LINUX UIMAGE/OTA
	 * |             |
	 * +-------------+ <------- C000 4000  kernel address
	 * |             | KERNEL_PARAM
	 * +-------------+ <------- C000 0100
	 * |             |
	 * +-------------+ <------- C000 0000
	 *
	 *********************SRAM***************************************
	 *
	 * +-------------+ <------- 20 4000
	 * |             | GPIO CONFIGURATION
	 * +-------------+ <------- 20 1C00
	 * |             | AUTOCOMMAND
	 * +-------------+ <------- 20 0200
	 * |             |
	 * +-------------+ <------- 20 0000
	 *
	 ****************************************************************/

	/* initialize heap */
	heap_start = DRAMBASE + ((dram_size - dram_size / 4 - (uint32_t)CONFIG_HOLESIZE) << 20);
	heap_end   = DRAMBASE + ((dram_size - (uint32_t)CONFIG_FREEBUFFERSIZE) << 20);

	heap_init((void *)heap_start, heap_end - heap_start);

	/* initializes UART */
	uart_init();

	rtc_init();

#ifdef CONFIG_ENABLE_IRQ
	gx_irq_init();
#endif

#ifdef CONFIG_ENABLE_IRR
	irr_init();
#endif

	arch_init();

	gxflash_init();

#ifdef CONFIG_ENABLE_NET
	net_init();
#endif

	if(partition_init() != 0) {
		printf("\nwarning! partition table no found, use default partition table:\n");
		ret = -1;
	}
	partition_printf();

	return ret;
}

static void gx_print_info(void)
{
	/* shows greetings */
	printf("\nGxLoader " BOOTLOADER_VERSIONSTR " \n\n");

	printf("cpu family\t: %s\n"     , CONFIG_ARCH);
	printf("chip model\t: %s\n"     , CONFIG_CPU);
	printf("board type\t: %s\n"     , CONFIG_BOARD);
	printf("memory size\t: %lu MB\n", dram_size);
	printf("Flash size\t: %u MB\n"  , gxflash_getsize() >> 20);
	gx_print_allregisters();
}

int entry(uint32_t ddr_size)
{
	extern int __bss_start__, __bss_end__;

	/* clears BSS section */
	memset(&__bss_start__, 0, (uint32_t)&__bss_end__ - (uint32_t)&__bss_start__);

	dram_size = (unsigned long)CONFIG_DDRSIZE;
	memsize_parse(&dram_size);

	loader_init();

	gx_print_info();

	g_start_time = gxos_get_rtc_time_ms();

#ifdef CONFIG_ENABLE_LOGO
	gx_show_logo();
#endif

#ifdef CONFIG_ENABLE_OTA
	gxota_entry(); // check ota update status
#endif
	bootmenu();

	return 0;
}

