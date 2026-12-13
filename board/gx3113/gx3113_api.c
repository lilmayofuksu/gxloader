/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#include "stdio.h"
#include "string.h"

#include "io.h"
#include "irqs.h"
#include "config.h"
#include "gx3113_gpio.h"
#include "gxhwlib_registers.h"

#include "util.h"
#include "gx_api.h"

static unsigned int irq_num[NR_IRQS] = {0};
static unsigned int fiq_num[NR_IRQS] = {0};
static unsigned int irq_channel[NR_IRQS] = {0};

extern int board_init(void);
extern void gpio_init(void);
extern void gx_setup_panel(void);
extern void gx_rtc_delay_us(volatile unsigned int delay);

//
// SDRAM
//

static unsigned int gx_getfreq(unsigned int flag)
{
	unsigned long freq;
	unsigned int reg, nf, nr, out_divi, no;

	switch (flag)
	{
		case 1:
			reg = __raw_readl(REG_BASE_CHIPCONFIG + PLL1_CONFIG);
			break;

		case 2:
			reg = __raw_readl(REG_BASE_CHIPCONFIG + PLL2_CONFIG);
			break;

		default:
			return 0;
	}

	nf = reg & 0x00ff;
	nr = (reg >> 8) & 0x001f;
	out_divi = (reg >> 13) & 0x0003;
	switch (out_divi)
	{
		case 1:
			no = 1;
			break;

		case 2:
			no = 2;
			break;

		case 3:
			no = 4;
			break;

		default:
			return 0;
	}

	freq = (GX_EXT_CLOCK / 1000000) * nf * 2;
	freq = freq / (no * nr);

	return (unsigned int)freq;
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
	irq_num[10]     = 0;
	irq_num[56]     = 1;
	irq_num[33]     = 2;  /* DEMUX */
	irq_num[36]     = 3;  /* Audio AD */
	irq_num[37]     = 4;  /* Audio MCU */
	irq_num[38]     = 5;  /* Audio IIS */
	irq_num[39]     = 6;  /* Audio spdif */
	irq_num[40]     = 7;  /* VIDEO frame 0 */
	irq_num[41]     = 8;  /* VIDEO frame 1 */
	irq_num[42]     = 9;  /* VIDEO working 0 */
	irq_num[43]     = 10; /* VIDEO working 1 */
	irq_num[44]     = 11; /* VIDEO Incident 0 */
	irq_num[45]     = 12; /* VIDEO Incident 1 */
	irq_num[46]     = 13; /* Display controller */
	irq_num[47]     = 14; /* VIDEO MCU */
	irq_num[4]      = 15; /* IRR */
	irq_num[9]      = 16; /* RTC 0 */
	irq_num[5]      = 17; /* I2C 0 */
	irq_channel[0]  = 10;
	irq_channel[1]  = 56;
	irq_channel[2]  = 33;
	irq_channel[3]  = 36;
	irq_channel[4]  = 37;
	irq_channel[5]  = 38;
	irq_channel[6]  = 39;
	irq_channel[7]  = 40;
	irq_channel[8]  = 41;
	irq_channel[9]  = 42;
	irq_channel[10] = 43;
	irq_channel[11] = 44;
	irq_channel[12] = 45;
	irq_channel[13] = 46;
	irq_channel[14] = 47;
	irq_channel[15] = 4;  /* IRR */
	irq_channel[16] = 9;  /* RTC */
	irq_channel[17] = 5;  /* I2C */

	__raw_writel(0x2421380a, REG_INTC_BASE + INTX_IRQ_NSOURCE03_00);
	__raw_writel(0x28272625, REG_INTC_BASE + INTX_IRQ_NSOURCE07_04);
	__raw_writel(0x2c2b2a29, REG_INTC_BASE + INTX_IRQ_NSOURCE11_08);
	__raw_writel(0x042f2e2d, REG_INTC_BASE + INTX_IRQ_NSOURCE15_12);
	__raw_writel(0xFFFF0509, REG_INTC_BASE + INTX_IRQ_NSOURCE19_16);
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
	return;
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
	unsigned int irq    = 0;
	unsigned int mask   = 1;
	unsigned int status = 0;

	status = *(volatile unsigned int*)(REG_INTC_BASE + INTC_irq_STATUS);

	for (i = 0; status; ++i, mask <<= 1) {
		if (status & mask) {
			status &= ~mask;
			irq     = irq_channel[i];
			gx_mask_irq(irq);	/* If no handler, left it masked */
			if (s_irq_info[i].handler) {
				s_irq_info[i].handler(irq, s_irq_info[i].pdata);
				gx_unmask_irq(irq);
			}
		}
	}

	/* check status II for 64 INTs */
	if (NR_IRQS <= 32)
		return;

	status = *(volatile unsigned int*)(REG_INTC_BASE + INTC_irq_STATUS_HI);
	mask   = 1;
	for (i = 32; status; ++i, mask<<=1) {
		if (status & mask) {
			status &= ~mask;
			irq     = irq_channel[i];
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

static struct
{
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

#ifdef CONFIG_ENABLE_VEDIO
static void gx_setup_vedio(void)
{
	unsigned long vedio_cfg = 0;

	if (CONFIG_SDCCLK<=0x0000c931)
		vedio_cfg = 0x7ff; /* <= 147 MHz */
	else if (CONFIG_SDCCLK<=0x0000c936)
		vedio_cfg = 0xfff; /* <= 162 MHz */
	else
		vedio_cfg = 0xffff; /* > 162 MHz */

	*(volatile unsigned long*)VEDIO_REGADDR1 = vedio_cfg;
	*(volatile unsigned long*)VEDIO_REGADDR2 = vedio_cfg;
	*(volatile unsigned long*)VEDIO_REGADDR3 = vedio_cfg;
	*(volatile unsigned long*)VEDIO_REGADDR4 = vedio_cfg;
}
#endif

#ifdef CONFIG_ENABLE_USB
static void gx_setup_usb(void)
{
	// TODO GX3110
	*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + CLK_DIV_CONFIG   ) |= (1<<20)|(1<<21);
	*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB0 )  = 0;
	*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB0 )  = 0xc1F07C1F;
	*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB1 )  = 0;
	*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + DTO5_CONFIG_USB1 )  = 0xc1F07C1F;
	*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + CLOCK_SOURCE_SEL ) |= (1 << 1) | (1 << 2);
}
#endif

#ifdef CONFIG_ENABLE_NET
static void gx_setup_net(void)
{
	/* PHY reset sequence: APORT31 low -> high (after 10ms at least) */
	//*(volatile unsigned long*)(GX_REG_VIRTUAL_BASE1 + 0x507000) |= 1<<31;
	//*(volatile unsigned long*)(GX_REG_VIRTUAL_BASE1 + 0x507004) &= ~(1<<31);
	//gx_msleep(20);
	//*(volatile unsigned long*)(GX_REG_VIRTUAL_BASE1 + 0x507004) = 1<<31;
	//
	//*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + ETH_CONFIG ) = 0;
	//*(volatile unsigned long*)(GX_REG_VIRTUAL_BASE2 + 0x20000030) = 0x00000401;
	//*(volatile unsigned long*)(GX_REG_VIRTUAL_BASE2 + 0x20000034) = 0x00000181;
	//*(volatile unsigned long*)(GX_REG_VIRTUAL_BASE2 + 0x2000002c) = 0x00000004;
}
#endif

#ifdef CONFIG_ENABLE_CLOSE_PINGPANG
static void gx_setup_pingpang(void)
{
	*(volatile unsigned long*)(REG_BASE_DRAM + 0x028)        = 0;
	*(volatile unsigned long*)(REG_BASE_DRAM + TASK_LOCK_EN) = 0;
	*(volatile unsigned long*)(REG_BASE_DRAM + DDR_PP_EN)    = 0;
}
#endif

void gx_print_allregisters(void)
{
	unsigned long cpu_freq = 0;
	unsigned long ddr_freq = 0;
	unsigned long fre_flag= 0;

	fre_flag = 1;
	cpu_freq = gx_getfreq(fre_flag);
	printf("cpu freq\t: %lu MHz\r\n", cpu_freq);

	fre_flag = 2;
	ddr_freq = gx_getfreq(fre_flag);
	printf("memory freq\t: %lu MHz\r\n", ddr_freq);

#ifdef CONFIG_DEVEL
	unsigned long ahb_div = 0;
	ahb_div = ((*(volatile unsigned long*)(REG_BASE_CHIPCONFIG + CLK_DIV_CONFIG)) >> 16) & 0x0f;

	if (!ahb_div)
		ahb_div = 1;

	printf("AHB Freq\t: %lu MHz\r\n", cpu_freq / ahb_div);

	printf("DDRLATCLK\t:%08x \r\n",   *(volatile unsigned int *)(REG_BASE_DRAM + TIMING_CONFIG   ));
	printf("DDRDLL_PHASE\t:%08x\r\n", *(volatile unsigned int *)(REG_BASE_CHIPCONFIG + DLL1_CONFIG      ));
	printf("MODCLK_SEL\t:%08x\r\n",   *(volatile unsigned int *)(REG_BASE_CHIPCONFIG + CLOCK_SOURCE_SEL ));
	printf("PLLDTOCLK\t:%08x\r\n",    *(volatile unsigned int *)(REG_BASE_CHIPCONFIG + PLL4_CONFIG));

	printf("SDCSTATUS\t:%08x\r\n",    *(volatile unsigned int *)(REG_BASE_DRAM + 0x10));
	printf("PINGPANG\t:%08x\r\n",     *(volatile unsigned int *)(REG_BASE_DRAM + 0x28));
	printf("PINGPANG\t:%08x\r\n",     *(volatile unsigned int *)(REG_BASE_DRAM + 0x2c));
	printf("PINGPANG\t:%08x\r\n",     *(volatile unsigned int *)(REG_BASE_DRAM + 0x14));

	printf("PINMUX_PORTC\t:%08x\r\n", *(volatile unsigned int *)REG_PINMUX_PORTC );
	printf("PINMUX_PORTB\t:%08x\r\n", *(volatile unsigned int *)REG_PINMUX_PORTB );
	printf("PINMUX_PORTA\t:%08x\r\n", *(volatile unsigned int *)REG_PINMUX_PORTA );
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

#ifdef CONFIG_ENABLE_PANEL
	gx_setup_panel();
#endif

#ifdef CONFIG_ENABLE_USB
	gx_setup_usb();
#endif

#ifdef CONFIG_ENABLE_NET
	gx_setup_net();
#endif

#ifdef CONFIG_ENABLE_VEDIO
	/* configuring vedio registers */
	gx_setup_vedio();
#endif


#ifdef CONFIG_ENABLE_CLOSE_PINGPANG
	gx_setup_pingpang();
#endif
}

