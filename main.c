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

#include "bootmenu.h"
#include "rtc.h"
#include "gxhwlib_registers.h"
#include "gx3201/gx3201_gpio.h"
#include "io.h"

void arch_init(void);
void create_cmdline(const char *buf);
void heap_add(void *startptr, unsigned int size);
int gx_timer_init(void);
void uart_init_port(int baudrate, int port);
void board_early_init(void);
int partition_init(int flag);
void partition_printf_all(void);
void gx_print_allregisters(void);
int net_init(void);

unsigned long dram_size = 0;

#define GPIO_MAX	255

struct gpio_entry {
	unsigned char valid;
	unsigned char vir;
	unsigned char phy;
	unsigned char dir:1;
	unsigned char level:1;
};

struct gpio_info {
	struct gpio_entry entry[GPIO_MAX];
	unsigned int base[3];
	unsigned int count;
};

static struct gpio_info *gpio_info;

void memory_init(void)
{
	heap_add((void *)0x90C00000, 0x3160000);
	heap_init((void *)0x90000000, 0xC00000);
	create_cmdline("mem=24M@0x10000000 videomem=40M@0x11800000 mem_end console=ttyS0,115200 init=/init");
}

int gx_gpio_init(void);

int loader_init(void)
{
	int ret = 0;

	memory_init();
	gx_timer_init();
	arch_init();
	uart_init_port(CONFIG_UART_BAUDRATE, 0);
	rtc_init();
	board_early_init();
	gx_gpio_init();
	gxflash_init();

#ifdef CONFIG_ENABLE_NET
	net_init();
#endif

	if(partition_init(0) != 0) {
		printf("\nwarning! partition table no found, use default partition table:\n");
		ret = -1;
	}
	partition_printf_all();

	return ret;
}

int gx_gpio_getinfo(unsigned int vir, unsigned int *phy, unsigned int *base, int *offs)
{
	struct gpio_entry *e;

	if (vir >= GPIO_MAX)
		return -1;

	e = &gpio_info->entry[vir];
	if (e->vir != vir || !e->valid)
		return -1;

	*phy = e->phy;
	if (*phy < 32) {
		*base = gpio_info->base[0];
		*offs = *phy;
	} else if (*phy < 64) {
		*base = gpio_info->base[1];
		*offs = *phy - 32;
	} else if (*phy < 96) {
		*base = gpio_info->base[2];
		*offs = *phy - 64;
	} else
		return -1;

	return 0;
}

int gx_gpio_setlevel(unsigned int vir, unsigned int level)
{
	unsigned int phy = 0;
	int offs = 0;
	unsigned int base;
	int ret;

	if (level > 1)
		return -1;
	ret = gx_gpio_getinfo(vir, &phy, &base, &offs);
	if (ret < 0)
		return ret;

	gpio_info->entry[vir].level = level;
	if (level) {
		__raw_writel(1 << offs, base + 8);
		return 0;
	}
	__raw_writel(1 << offs, base + 12);
	return level;
}

int gx_gpio_init(void)
{
	int i;
	unsigned int j;
	struct gpio_sram_table *sram = (struct gpio_sram_table *)GPIO_SRAM_TABLE;
	struct gpio_entry_bootloader *s;

	if (gpio_info)
		return 0;

	gpio_info = malloc(sizeof(struct gpio_info));
	if (!gpio_info) {
		printf("gpio malloc failed!\n");
		goto fail;
	}

	gpio_info->base[0] = REG_BASE_gpio1;
	gpio_info->base[1] = REG_BASE_gpio2;
	gpio_info->base[2] = REG_BASE_gpio3;
	gpio_info->count = 0;

	for (i = 0; i < GPIO_MAX; i++) {
		gpio_info->entry[i].valid = 0;
		gpio_info->entry[i].vir = i;
		gpio_info->entry[i].phy = i;
		gpio_info->entry[i].dir = 0;
		gpio_info->entry[i].level = 0;
	}

	if (sram->magic == GPIO_SRAM_MAGIC && sram->valid && sram->entry_num != GPIO_MAX) {
		s = sram->entry;
		for (j = 0; j < sram->entry_num; j++, s++) {
			if (s->phy_gpio > 95 || s->vir_gpio == GPIO_MAX)
				goto fail;
			gpio_info->entry[s->vir_gpio].valid = s->config_valid;
			gpio_info->entry[s->vir_gpio].vir = s->vir_gpio;
			gpio_info->entry[s->vir_gpio].phy = s->phy_gpio;
			gpio_info->entry[s->vir_gpio].dir = s->io_mode;
			gpio_info->entry[s->vir_gpio].level = s->output_value;
		}
	} else {
		for (i = 0; i < GPIO_MAX; i++)
			gpio_info->entry[i].valid = 0;
	}

	for (i = GPIO_MAX; i > 0; i--);

	return 0;

fail:
	if (gpio_info) {
		free(gpio_info);
		gpio_info = NULL;
	}
	return -1;
}

struct loader_hooks {
	void (*init)(void);
	void (*exit)(void);
	int (*pre_menu)(void);
};

struct loader_hooks g_loader_hooks;

void board_late_init(void);
int board_check_upgrade(void);

int entry(void)
{
	extern int __bss_start__, __bss_end__;
	char map[3];
	int type, i;

	memset(&__bss_start__, 0, (uint32_t)&__bss_end__ - (uint32_t)&__bss_start__);

	loader_init();
	board_late_init();
	board_check_upgrade();

	type = flash_get_type();
	flash_get_device_map(map);

	printf("\nGxLoader sdk_test (7c121b473a42c2abf512c7f0629a76abb14df0f9) 2020\xe5\xb9\xb4 12\xe6\x9c\x88 11\xe6\x97\xa5 \xe6\x98\x9f\xe6\x9c\x9f\xe4\xba\x94 17:27:47 CST \n\n");
	printf("cpu family\t: %s\n", "CSKY");
	printf("chip model\t: %s\n", "gx6605s");
	printf("board type\t: %s\n", "generic");
	printf("memory size\t: %lu MB\n", 64UL);

	for (i = 0; i < 3; i++) {
		if (map[i] != 1)
			continue;
		flash_switch_type(i);
		printf("Flash type\t: %s\n", gxflash_get_name());
		printf("Flash size\t: %u MB\n", gxflash_get_info(3) >> 20);
	}
	gx_print_allregisters();
	flash_switch_type(type);

	g_start_time = gxos_get_rtc_time_ms();

	if (g_loader_hooks.pre_menu)
		g_loader_hooks.pre_menu();

	bootmenu();

	while (1);
}
