/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

/* This file is part of the Nationalchip boot loader */

#include "stdio.h"
#include "string.h"
#include "flash.h"
#include "config.h"

extern unsigned long g_start_time ;
extern void uart_init(int baudrate, int port);
extern void arch_init(void);
extern unsigned char irr_init(void);
extern int main_downloader(void);

int entry(uint32_t ddr_size)
{
	unsigned long dram_size       = 0;
	unsigned long heap_start = 0;
	unsigned long heap_end   = 0;
	extern int __bss_start__, __bss_end__;

	/* clears BSS section */
	memset(&__bss_start__, 0, (uint32_t)&__bss_end__ - (uint32_t)&__bss_start__);

	dram_size = (unsigned long)CONFIG_DDRSIZE;

	/* initialize heap */
	heap_start = DRAMBASE + ((dram_size - dram_size / 4 - (uint32_t)CONFIG_HOLESIZE) << 20);
	heap_end   = DRAMBASE + ((dram_size - (uint32_t)CONFIG_FREEBUFFERSIZE) << 20);
	heap_init((void *)heap_start, heap_end - heap_start);

	/* module init */
	uart_init(CONFIG_UART_BAUDRATE, 0);
	arch_init();
	gxflash_init();

	main_downloader();
 
	return 0;
}

