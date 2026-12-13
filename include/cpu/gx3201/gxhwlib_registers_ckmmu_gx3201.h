#ifndef __EMHWLIB_REGISTERS_CSKY_GX3201_H__
#define __EMHWLIB_REGISTERS_CSKY_GX3201_H__

/*
 * GX3201 Register Base Addresses
 */

/*
 * Base Address : interrupt
 */

#define INTC_irq_STATUS          0x00
#define INTC_irq_PENDSTATUS      0x10
#define INTC_irq_ENSET           0x20
#define INTC_irq_ENABLECLR       0x30
#define INTC_irq_ENABLEINT       0x40
#define INTC_irq_MASK            0x50	/* INTMASK register */

#define INTC_irq_STATUS_HI       0x04
#define INTC_irq_PENDSTATUS_HI   0x14
#define INTC_irq_ENSET_HI        0x24
#define INTC_irq_ENABLECLR_HI    0x34
#define INTC_irq_ENABLEINT_HI    0x44
#define INTC_irq_MASK_HI         0x54

#define INTX_IRQ_NSOURCE03_00    0x60
#define INTX_IRQ_NSOURCE07_04    0x64
#define INTX_IRQ_NSOURCE11_08    0x68
#define INTX_IRQ_NSOURCE15_12    0x6c
#define INTX_IRQ_NSOURCE19_16    0x70
#define INTX_IRQ_NSOURCE23_20    0x74
#define INTX_IRQ_NSOURCE27_24    0x78
#define INTX_IRQ_NSOURCE31_28    0x7c
#define INTX_IRQ_NSOURCE35_32    0x80
#define INTX_IRQ_NSOURCE39_36    0x84
#define INTX_IRQ_NSOURCE43_40    0x88
#define INTX_IRQ_NSOURCE47_44    0x8c
#define INTX_IRQ_NSOURCE51_48    0x90
#define INTX_IRQ_NSOURCE55_52    0x94
#define INTX_IRQ_NSOURCE59_56    0x98
#define INTC_IRQ_NSOURCE63_60    0x9c

#define INTC_fiq_STATUS          0x100
#define INTC_fiq_PENDSTATUS      0x110
#define INTC_fiq_ENSET           0x120
#define INTC_fiq_ENABLECLR       0x130
#define INTC_fiq_ENABLEINT       0x140
#define INTC_fiq_MASK            0x150	/* INTMASK register */

#define INTC_fiq_STATUS_HI       0x104
#define INTC_fiq_PENDSTATUS_HI   0x114
#define INTC_fiq_ENSET_HI        0x124
#define INTC_fiq_ENABLECLR_HI    0x134
#define INTC_fiq_ENABLEINT_HI    0x144
#define INTC_fiq_MASK_HI         0x154

#define INTX_FIQ_NSOURCE03_00    0x160
#define INTX_FIQ_NSOURCE07_04    0x164
#define INTX_FIQ_NSOURCE11_08    0x168
#define INTX_FIQ_NSOURCE15_12    0x16c
#define INTX_FIQ_NSOURCE19_16    0x170
#define INTX_FIQ_NSOURCE23_20    0x174
#define INTX_FIQ_NSOURCE27_24    0x178
#define INTX_FIQ_NSOURCE31_28    0x17c
#define INTX_FIQ_NSOURCE35_32    0x180
#define INTX_FIQ_NSOURCE39_36    0x184
#define INTX_FIQ_NSOURCE43_40    0x188
#define INTX_FIQ_NSOURCE47_44    0x18c
#define INTX_FIQ_NSOURCE51_48    0x190
#define INTX_FIQ_NSOURCE55_52    0x194
#define INTX_FIQ_NSOURCE59_56    0x198
#define INTC_FIQ_NSOURCE63_60    0x19c


/*
 * Base Address : gpio
 */
#define REG_BASE_gpio1           (0x00305000 + GX_REG_VIRTUAL_BASE1)
#define REG_BASE_gpio2           (0x00306000 + GX_REG_VIRTUAL_BASE1)
#define REG_BASE_gpio3           (0x00307000 + GX_REG_VIRTUAL_BASE1)

#define GPIO_DIR_CFG             0x00
#define GPIO_OUTPUT_VALUE        0x04
#define GPIO_OUTOUT_SET          0x08
#define GPIO_OUTOUT_CLR          0x0c

//timer  register define	must be confirm later
#define TIMER_STATUS                0x00
#define TIMER_VALUE                 0x04
#define TIMER_CONTROL               0x10
#define TIMER_CONFIG                0x20
#define TIMER_PRE                   0x24
#define TIMER_INI                   0x28

//all must be confirm later
#define CLK_DIV_CONFIG           0x24
#define PLL1_CONFIG              0xc0 /* PLL1 configure register  cpu*/
#define PLL2_CONFIG              0xc4 /* PLL2 configure register  sdc*/
#define PLL3_CONFIG              0xc8 /* PLL3 configure register  */
#define PLL4_CONFIG              0xcc /* PLL4 configure register */
#define PLL_DDR_CONFIG           0xe0 /* PLL4 configure register for DDR */
#define DTO7_CONFIG              0x40 /* DTO7 configure register */
#define CLOCK_SOURCE_SEL         0x170 /* clock source select register */
#define DLL1_CONFIG              0x150 /* dll1 configure register */
#define CHIP_COLD_RST_SET        0x4
#define CHIP_COLD_RST_CLR        0x8
#define CHIP_HOT_RST_SET         0x00 /* mpeg host reset 1 set register */
#define CHIP_HOT_RST_CLR         0x08 /* mpeg host reset 1 clear register */
#define PIN_FUNCTION_FLASH       0x130 /*pin duplicate for norflash/spiflash/nandflash*/ 
#define PIN_FUNCTION_NET         0x138 /*pin duplicate for net*/

#define ETH_CONFIG               0x1b0 /*ETH*/

#define DTO5_CONFIG_USB0          0x38/*frequency division for USB 0*/
#define DTO5_CONFIG_USB1          0x3c /*frequency division for USB 1*/


#define TIMING_CONFIG            0x0000
#define DRAM_CONFIG              0x0004
#define SDC_STATUS               0x0010
#define TASK_LOCK_EN             0x0014
#define DDR_PP_EN                0x002c
#define PAD_CONFIG               0x0030

#define BUF0_CAP                 0x0200
#define BUF0_EMPTY_GATE          0x0240
#define BUF0_FULL_GATE           0x0280
#define BUF0_ALMOST_EMPTY_GATE   0x02c0
#define BUF0_ALMOST_FULL_GATE    0x0300
#define BUF0_SKIP_FORBID_GATE    0x0340
#define BUF0_REPEAT_FORBID_GATE  0x0380
#define BUF_EMPTY_GATE_EN        0x03c0
#define BUF_FULL_GATE_EN         0x03c4
#define BUF_SKIP_FORBID_GATE_EN  0x03c8
#define BUF_REPEAT_FORBID_GATE_EN  0x03cc
#define BUF_COUNTER_CLR          0x03d0
#define BUF_ENABLE               0x03d4
#define BUF0_ID                  0x03e0
#define BUF0_COUNTER             0x0420
#define CPU_BUF_CONFIG           0x0460

#define SDC_INT_EN1              0x0018
#define SDC_INT_EN2              0x0120
#define SDC_INT_EN3              0x0124
#define SDC_INT2                 0x0128
#define SDC_INT3                 0x012c
#define SDC_INT1                 0x001c
#define BIT_CHIP_DRAM_NUM        9
#define BIT_DRAM_CONFIG1         6
#define BIT_DRAM_CONFIG2         3
#define BIT_DDR_MODE             0

#endif				/* __EMHWLIB_REGISTERS_TANGO15_H__ */

/* End of generated file ../emhwlib_hal/include/tango15/emhwlib_registers_tango15.h */
