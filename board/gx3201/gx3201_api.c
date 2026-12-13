/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

/* This file is part of the GX3201 boot loader */

#include "stdio.h"
#include "string.h"

#include "io.h"
#include "irqs.h"
#include "config.h"
#include "gxhwlib_registers.h"

#include "util.h"
#include "gx_api.h"
#include "gx3201/cpu_config.h"

static unsigned int irq_num[NR_IRQS] = {0};
static unsigned int fiq_num[NR_IRQS] = {0};
static unsigned int irq_channel[NR_IRQS] = {0};

extern int board_init(void);
extern void gx_rtc_delay_us(volatile unsigned int delay);

void dcache_flush(void)
{
	//dcache clr & inv
	asm volatile(	"movi r7, 0x32;"
			"sync;"
			"mtcr r7, cr17;"
			:
			:
			:"r7","memory"
			);
}

void icache_flush(void)
{
	//icache invalidate before jumping to freshly-loaded code (gen+redline do this
	//in run_kernel in addition to dcache_flush; 0x31 = INV counterpart of dcache 0x32 CLR)
	asm volatile(	"movi r7, 0x31;"
			"sync;"
			"mtcr r7, cr17;"
			:
			:
			:"r7","memory"
			);
}


void udelay(unsigned int usec)
{
	gx_rtc_delay_us(usec);
}

void mdelay(unsigned int msec)
{
	while (msec-- > 0)
		udelay(998);
}


//
// interrupt / fast interrupt control
//

void gx_irq_init(void)
{
	irq_num[10] = 0;
	irq_num[56] = 1;
	irq_num[33] = 2; /* DEMUX */
	irq_num[36] = 3; /* Audio AD */
	irq_num[37] = 4; /* Audio MCU */
	irq_num[38] = 5; /* Audio IIS */
	irq_num[39] = 6; /* Audio spdif */
	irq_num[40] = 7; /* VIDEO frame 0 */
	irq_num[41] = 8; /* VIDEO frame 1 */
	irq_num[42] = 9; /* VIDEO working 0 */
	irq_num[43] = 10; /* VIDEO working 1 */
	irq_num[44] = 11; /* VIDEO Incident 0 */
	irq_num[45] = 12; /* VIDEO Incident 1 */
	irq_num[46] = 13; /* Display controller */
	irq_num[47] = 14; /* VIDEO MCU */
	irq_num[4] = 15; /* IRR */
	irq_num[9] = 16; /* RTC 0 */
	irq_channel[0] = 10;
	irq_channel[1] = 56;
	irq_channel[2] = 33;
	irq_channel[3] = 36;
	irq_channel[4] = 37;
	irq_channel[5] = 38;
	irq_channel[6] = 39;
	irq_channel[7] = 40;
	irq_channel[8] = 41;
	irq_channel[9] = 42;
	irq_channel[10] = 43;
	irq_channel[11] = 44;
	irq_channel[12] = 45;
	irq_channel[13] = 46;
	irq_channel[14] = 47;
	irq_channel[15] = 4;/* IRR */
	irq_channel[16] = 9;

	__raw_writel(0x2421380a, REG_INTC_BASE + INTX_IRQ_NSOURCE03_00);
	__raw_writel(0x28272625, REG_INTC_BASE + INTX_IRQ_NSOURCE07_04);
	__raw_writel(0x2c2b2a29, REG_INTC_BASE + INTX_IRQ_NSOURCE11_08);
	__raw_writel(0x042f2e2d, REG_INTC_BASE + INTX_IRQ_NSOURCE15_12);
	__raw_writel(0xFFFFFF09, REG_INTC_BASE + INTX_IRQ_NSOURCE19_16);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE23_20);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE27_24);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE31_28);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE35_32);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE39_36);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE43_40);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE47_44);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE51_48);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE55_52);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTX_IRQ_NSOURCE59_56);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTC_IRQ_NSOURCE63_60);

	/* enable all interrupts */
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTC_irq_ENABLEINT);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTC_irq_ENABLEINT_HI);
	/* mask all interrupts */
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTC_irq_MASK);
	__raw_writel(0xFFFFFFFF, REG_INTC_BASE + INTC_irq_MASK_HI);
}

void gx_fiq_init(void)
{

}

void gx_mask_irq(unsigned int irq)
{
	unsigned int reg = 0;
	unsigned int channel = irq_num[irq];

	if (channel >= 32) {
		reg = __raw_readl(REG_INTC_BASE+INTC_irq_MASK) | 1<<(channel-32);
		__raw_writel(reg, REG_INTC_BASE+INTC_irq_MASK_HI);
	}
	else {
		reg = __raw_readl(REG_INTC_BASE+INTC_irq_MASK) | 1<<channel;
		__raw_writel(reg, REG_INTC_BASE+INTC_irq_MASK);
	}
}

void gx_unmask_irq(unsigned int irq)
{
	unsigned int reg = 0;
	unsigned int channel = irq_num[irq];

	if (channel >= 32) {
		reg = __raw_readl(REG_INTC_BASE+INTC_irq_MASK_HI) &~ (1<<(channel-32));
		__raw_writel(reg, REG_INTC_BASE+INTC_irq_MASK_HI);
	}
	else {
		reg = __raw_readl(REG_INTC_BASE+INTC_irq_MASK) &~ (1<<channel);
		__raw_writel(reg, REG_INTC_BASE+INTC_irq_MASK);
	}
}

void gx_mask_fiq(unsigned int fiq)
{
	unsigned int reg = 0;
	unsigned int channel = fiq_num[fiq];

	if (channel >= 32) {
		reg = __raw_readl(REG_INTC_BASE+INTC_fiq_MASK) | 1 << (channel - 32);
		__raw_writel(reg, REG_INTC_BASE+INTC_fiq_MASK_HI);
	}
	else {
		reg = __raw_readl(REG_INTC_BASE+INTC_fiq_MASK) | 1<<channel;
		__raw_writel(reg, REG_INTC_BASE+INTC_fiq_MASK);
	}
}

void gx_unmask_fiq(unsigned int fiq)
{
	unsigned int reg = 0;
	unsigned int channel = fiq_num[fiq];

	if (channel >= 32) {
		reg = __raw_readl(REG_INTC_BASE+INTC_fiq_MASK) &~ (1<<(channel-32));
		__raw_writel(reg, REG_INTC_BASE+INTC_fiq_MASK_HI);
	}
	else {
		reg = __raw_readl(REG_INTC_BASE+INTC_fiq_MASK) &~ (1<<channel);
		__raw_writel(reg, REG_INTC_BASE+INTC_fiq_MASK);
	}
}

//
// interrupt handler
//
static struct {
	irq_handler_t handler;
	void *pdata;
} s_irq_info[NR_IRQS];

/* wangyi: USELESS now */
void gx_enable_irq(void)
{

}

void gx_disable_irq(void)
{
}

int gx_irqenabled(void)
{
	return 0;
}

void gx_request_irq(int irq, irq_handler_t handler, void *pdata)
{
	s_irq_info[irq_num[irq]].handler = handler;
	s_irq_info[irq_num[irq]].pdata = pdata;
	gx_unmask_irq(irq);
}

void gx_free_irq(int irq)
{
	gx_mask_irq(irq);
	s_irq_info[irq_num[irq]].handler = 0;
	s_irq_info[irq_num[irq]].pdata = 0;
}

void gx_irq_handler(void)
{
	int i = 0;
	unsigned int mask = 1;
	unsigned int status = 0;
	unsigned int irq = 0;

	status = *(volatile unsigned int*)(REG_INTC_BASE + INTC_irq_STATUS);

	for (i=0; status; ++i, mask<<=1) {
		if (status & mask) {
			status &= ~mask;
			irq = irq_channel[i];
			gx_mask_irq(irq);	/* If no handler, left it masked */
			if (s_irq_info[i].handler)
			{
				s_irq_info[i].handler(irq, s_irq_info[i].pdata);
				gx_unmask_irq(irq);
			}
		}
	}

	/* check status II for 64 INTs */
	if (NR_IRQS<=32)
		return;

	status = *(volatile unsigned int*)(REG_INTC_BASE + INTC_irq_STATUS_HI);

	mask = 1;
	for (i=32; status; ++i, mask<<=1) {
		if (status & mask) {
			status &= ~mask;
			irq = irq_channel[i];
			gx_mask_irq(irq);	/* If no handler, left it masked */
			if (s_irq_info[i].handler)
			{
				s_irq_info[i].handler(irq, s_irq_info[i].pdata);
				gx_unmask_irq(irq);
			}
		}
	}
}

//
// fast interrupt handler
//

static struct {
	fiq_handler_t handler;
	void *pdata;
} s_fiq_info[NR_IRQS];

void gx_enable_fiq(void)
{
}

void gx_disable_fiq(void)
{
}

void gx_request_fiq(int fiq, fiq_handler_t handler, void *pdata)
{
	s_fiq_info[fiq].handler = handler;
	s_fiq_info[fiq].pdata = pdata;
	gx_unmask_fiq(fiq);
}

void gx_free_fiq(int fiq)
{
	gx_mask_fiq(fiq);
	s_fiq_info[fiq].handler = NULL;
	s_fiq_info[fiq].pdata = NULL;
}

void gx_fiq_handler(void)
{
	int i;
	unsigned int mask;
	unsigned int status = __raw_readl(REG_INTC_BASE + INTC_fiq_STATUS);

	for (i = 0, mask = 1; status != 0; ++i, mask <<= 1) {
		if (status & mask) {
			status &= ~mask;
			gx_mask_fiq(i);	/* If no handler, left it masked */
			if (s_fiq_info[i].handler) {
				s_fiq_info[i].handler(i, s_fiq_info[i].pdata);
				gx_unmask_fiq(i);
			}
		}
	}
}

void HandleUndef(void)
{
	while (1);
}

void HandleSWI(void)
{
	while (1);
}

void HandlePabort(void)
{
	while (1);
}

void HandleDabort(void)
{
	while (1);
}

#ifdef CONFIG_ENABLE_NET
static void gx_setup_net(void)
{
}
#endif

void gx_print_allregisters(void)
{
	unsigned int div, cpu_fre;
	div = *(volatile unsigned int *)(CONFIG_BASE_MMU + CONFIG_DTO_BASE + 4 * (13 - 1)) & 0x3fffffff;
	cpu_fre = (unsigned long long)1188000000 * div / (1024 * 1024 * 1024);
	printf("cpu freq\t: %d MHz\r\n", cpu_fre/1000000);
	printf("memory freq\t: %d MHz\r\n", DDR_FREQUENCY_CONFIG/1000000);
}

/****************************************************
 *
 *Intialization for board-gx3201
 *
 * *************************************************/

void arch_init(void)
{
#if !defined(CONFIG_ENABLE_GDB_DEBUG) && !defined(CONFIG_GX6605S)
	/* gx6605s: stage1 mini-PLL already set CPU/DDR/UART clocks. The gx3201 full
	   controller re-switches the clock source (0x30A170) with no PLL-lock poll
	   (0x30A0E8) AND gates the denali_phy DDR clock (MPEG_CLK_INHIBIT_1SET bit29),
	   which is fatal while executing from DRAM. Redline does not run it here. */
	gx_setup_pll_full_controller();
#endif

	board_init();

#ifdef CONFIG_ENABLE_NET
	gx_setup_net();
#endif
}


