/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

/* This file is part of the GX3200 boot loader */

#include "stdio.h"
#include "string.h"

#include "io.h"
#include "irqs.h"
#include "config.h"
#include "gx3200_gpio.h"
#include "gxhwlib_registers.h"

#include "util.h"
#include "gx_api.h"

static unsigned int irq_num[NR_IRQS] = {0};
static unsigned int fiq_num[NR_IRQS] = {0};
static unsigned int irq_channel[NR_IRQS] = {0};

extern void board_init(void);
extern void gpio_init(void);
extern void gx_rtc_delay_us(volatile unsigned int delay);

//
// SDRAM
//

//unsigned int gx_get_sdram_freq(void)
//{
//    unsigned int reg, nf, nr, out_divi, no;
//    unsigned long clock;
//
//    reg = __raw_readl(REG_BASE_CHIPCONFIG + PLL2_CONFIG);
//    nf = reg & 0x00ff;
//    nr = (reg >> 8) & 0x001f;
//    out_divi = (reg >> 13) & 0x0003;
//
//    switch (out_divi)
//    {
//        case 1:
//            no = 1;
//            break;
//
//        case 2:
//            no = 2;
//            break;
//
//        case 3:
//            no = 4;
//            break;
//
//        default:
//            return 0;
//    }
//
//    clock = (GX_EXT_CLOCK / 1000000) * nf * 2;
//    clock = clock / (no * nr);
//
//    return clock;
//}
//
//
// Clock freq
//

//static unsigned int gx_getfreq(unsigned int flag)
//{
//    unsigned int reg, nf, nr, out_divi, no;
//    unsigned long freq;
//    switch (flag)
//    {
//        case 1:
//            reg = __raw_readl(REG_BASE_CHIPCONFIG + PLL1_CONFIG);
//            break;
//
//        case 2:
//            reg = __raw_readl(REG_BASE_CHIPCONFIG + PLL2_CONFIG);
//            break;
//
//        default:
//            return 0;
//    }
//
//    nf = reg & 0x00ff;
//    nr = (reg >> 8) & 0x001f;
//    out_divi = (reg >> 13) & 0x0003;
//    switch (out_divi)
//    {
//        case 1:
//            no = 1;
//            break;
//
//        case 2:
//            no = 2;
//            break;
//
//        case 3:
//            no = 4;
//            break;
//
//        default:
//            return 0;
//    }
//
//    freq = (GX_EXT_CLOCK / 1000000) * nf * 2;
//    freq = freq / (no * nr);
//
//    return (unsigned int)freq;
//}
//

void dcache_flush(void)
{
	//gx3200 doesn't open dcache
}

//
// Delay
//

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
		reg = __raw_readl(REG_INTC_BASE+INTC_irq_MASK) &~ (1<<(channel-32));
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
		reg = __raw_readl(REG_INTC_BASE+INTC_fiq_MASK) | 1<<(channel-32);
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
	unsigned int cpsr_reg;
	//printf("gx_enable_irq\n");

	__asm__ __volatile__("mrs %0, cpsr\n"	// get CPSR
			"bic %0, %0, #0x80\n"	// enable IRQ
			"msr cpsr_c, %0\n"	// set CPSR
			:"=r"(cpsr_reg)::"memory");
}

void gx_disable_irq(void)
{
	unsigned int cpsr_reg;

	__asm__ __volatile__("mrs %0, cpsr\n"	// get CPSR
			"orr %0, %0, #0x80\n"	// disable IRQ
			"msr cpsr_c, %0\n"	// set CPSR
			:"=r"(cpsr_reg)::"memory");
}

int gx_irqenabled(void)
{
	unsigned int cpsr_reg;

	__asm__ __volatile__("mrs %0, cpsr\n"	// get CPSR
			:"=r"(cpsr_reg));

	return (cpsr_reg & 0x80) ? 0 : 1;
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
			if (s_irq_info[i].handler) {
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
	unsigned int cpsr_reg;
	//printf("gx_enable_fiq\n");

	__asm__ __volatile__("mrs %0, cpsr\n"	// get CPSR
			"bic %0, %0, #0x40\n"	// enable FIQ
			"msr cpsr_c, %0\n"	// set CPSR
			:"=r"(cpsr_reg)::"memory");
}

void gx_disable_fiq(void)
{
	unsigned int cpsr_reg;

	__asm__ __volatile__("mrs %0, cpsr\n"	// get CPSR
			"orr %0, %0, #0x40\n"	// disable FIQ
			"msr cpsr_c, %0\n"	// set CPSR
			:"=r"(cpsr_reg)::"memory");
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

#ifdef CONFIG_ENABLE_USB
static void gx_setup_usb(void)
{
	// TODO GX3200
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + PLL4_CONFIG      )  = (2<<8) | (43);
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + PLL4_CONFIG      )  = (1<<15) | (2<<8) | (43);
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB0 )  = 0x00000000;
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB0 )  = 0xc1F07C1F;
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB1 )  = 0x00000000;
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB1 )  = 0xc1F07C1F;
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + CLK_DIV_CONFIG   ) |= ((1 << 20) | (1 << 21));
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + CLOCK_SOURCE_SEL ) |= ((1 << 1) | (1 << 2));
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + ETH_CONFIG       )  = 0x00000000;
	*(volatile unsigned int *)(REG_BASE_CHIPCONFIG + PIN_FUNCTION_NET )  = 0x0202AA80;
#ifndef CONFIG_ENABLE_LIB
	*(volatile unsigned int *)0x20000030                                 = 0x00000401;
	*(volatile unsigned int *)0x20000034                                 = 0x00000181;
	*(volatile unsigned int *)0x2000002c                                 = 0x00000004;
#else
	*(volatile unsigned int *)((0x20000000 >> 4) + 0x30 + GX_REG_VIRTUAL_BASE2) = 0x00000401;
	*(volatile unsigned int *)((0x20000000 >> 4) + 0x34 + GX_REG_VIRTUAL_BASE2) = 0x00000181;
	*(volatile unsigned int *)((0x20000000 >> 4) + 0x2c + GX_REG_VIRTUAL_BASE2) = 0x00000004;
#endif
}
#endif

#ifdef CONFIG_ENABLE_NET
static void gx_setup_net(void)
{
//    /* PHY reset sequence: APORT31 low -> high (after 10ms at least) */
//    *(volatile unsigned long*)0x507000 |= 1<<31;
//    *(volatile unsigned long*)0x507004 &= ~(1<<31);
//    gx_msleep(20);
//    *(volatile unsigned long*)0x507004 = 1<<31;
//
//    *(volatile unsigned long*)(REG_BASE_CHIPCONFIG + ETH_CONFIG ) = 0;
//    *(volatile unsigned long*)0x20000030 = 0x00000401;
//    *(volatile unsigned long*)0x20000034 = 0x00000181;
//    *(volatile unsigned long*)0x2000002c = 0x00000004;
}
#endif

void gx_print_allregisters(void)
{
	unsigned int ddr_reg_value;
	unsigned int pll_r, pll_od, pll_f;
	unsigned int cpu_freq = 0;
	unsigned int ddr_freq = 0;

	/*3200NRE:have be confirmed.*/
	ddr_reg_value = *(volatile unsigned long*)(REG_BASE_CHIPCONFIG + PLL_DDR_CONFIG);
	pll_r         = (ddr_reg_value >> 12) & 0xf;
	pll_od        = (ddr_reg_value >> 8) & 0xf;
	pll_f         = ddr_reg_value & 0xff;
	ddr_freq      = DEFAULT_EXT_CLOCK_XTAL * (pll_f + 1) / (pll_r + 1) / (pll_od + 1);	/*pay attention to overflow.*/
	cpu_freq      = ddr_freq;
	printf("cpu freq\t: %d MHz\r\n", cpu_freq/1000000);
	printf("memory freq\t: %d MHz\r\n", ddr_freq/1000000);

	/*3200NRE:have be confirmed.*/
#ifdef CONFIG_DEVEL
	unsigned int ahb_div  = 0;
	unsigned int sdc_reg_value, sdc_freq;

	sdc_reg_value = *(volatile unsigned long*)(REG_BASE_CHIPCONFIG + PLL2_CONFIG) ;
	pll_r         = (sdc_reg_value >> 12) & 0xf;
	pll_od        = (sdc_reg_value >> 8) & 0xf;
	pll_f         = sdc_reg_value & 0xff;
	sdc_freq      = DEFAULT_EXT_CLOCK_XTAL * (pll_f + 1) / (pll_r + 1) / (pll_od + 1);
	printf("SDC\t: %d MHz\r\n",sdc_freq/1000000);

	ahb_div = ((*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + CLK_DIV_CONFIG))>>16)&0x0f;
	switch(ahb_div) {
		case 0:
			ahb_div = 1;
			break;
		case 1:
			ahb_div = 2;
			break;
		case 2:
		case 3:
			ahb_div = 4;
			break;
		default :	//0x1XX 4-7
			ahb_div = 8;
			break;
	}
	printf("AHB Freq\t: %d MHz\r\n", cpu_freq/ahb_div/1000000);

	printf("[ CPUCLK            %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + PLL1_CONFIG) );
	printf("[ SDCCLK            %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + PLL2_CONFIG) );
	printf("[ DDRCLK            %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + PLL_DDR_CONFIG));
	printf("[ PLLDTOCLK         %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + PLL4_CONFIG));
	printf("[ CPUCLK_DIV        %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + CLK_DIV_CONFIG));
	printf("[ CLOCK_SOURCE_SEL  %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + CLOCK_SOURCE_SEL));

	printf("[ CHIP_HOT_RST_SET  %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + CHIP_HOT_RST_SET));
	printf("[ CHIP_HOT_RST_CLR  %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + CHIP_HOT_RST_CLR));

	printf("[ USB0_DTO          %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB0) );
	printf("[ USB1_DTO          %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB1) );
	printf("[ ETH_CONFIG        %08x ]\r\n", *(volatile unsigned int*)(REG_BASE_CHIPCONFIG + ETH_CONFIG));
	printf("[ 0x2000002c        %08x ]\r\n", *(volatile unsigned int*)0x2000002c);
	printf("[ 0x20000030        %08x ]\r\n", *(volatile unsigned int*)0x20000030);
	printf("[ 0x20000034        %08x ]\r\n", *(volatile unsigned int*)0x20000034);


	printf("[ PINMUX_PORTC      %08x ]\r\n", *(volatile unsigned int*)REG_PINMUX_PORTC);
	printf("[ PINMUX_PORTB      %08x ]\r\n", *(volatile unsigned int*)REG_PINMUX_PORTB);
	printf("[ PINMUX_PORTA      %08x ]\r\n", *(volatile unsigned int*)REG_PINMUX_PORTA);
#endif
}

/****************************************************
 *
 *Intialization for board-gx3113
 *
 * *************************************************/

void arch_init(void)
{
	board_init();

#ifdef CONFIG_ENABLE_USB
	gx_setup_usb();
#endif

#ifdef CONFIG_ENABLE_NET
	gx_setup_net();
#endif
}

