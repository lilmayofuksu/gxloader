#ifndef __EMHWLIB_REGISTERS_ARM_GX3200_H__
#define __EMHWLIB_REGISTERS_ARM_GX3200_H__

/*
 * GX3200 Register Base Addresses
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
#define REG_BASE_gpio1           (0x00507000 + GX_REG_VIRTUAL_BASE1)
#define REG_BASE_gpio2           (0x00506000 + GX_REG_VIRTUAL_BASE1)
#define REG_BASE_gpio3           (0x00505000 + GX_REG_VIRTUAL_BASE1)

#define GPIO_DIR_CFG             0x00
#define GPIO_OUTPUT_VALUE        0x04
#define GPIO_OUTOUT_SET          0x08
#define GPIO_OUTOUT_CLR          0x0c

//timer  register define
#define TIMER_STATUS                0x00
#define TIMER_VALUE                 0x04
#define TIMER_CONTROL               0x10
#define TIMER_CONFIG                0x20
#define TIMER_PRE                   0x24
#define TIMER_INI                   0x28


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


/*
 * Base Address : vpu
 */
#define REG_BASE_vpu             (0x01100000 + GX_REG_VIRTUAL_BASE1)

#define PP_CTRL                  0x0000
#define PP_ZOOM                  0x0004
#define PP_SIZE                  0x000c
#define PP_LEN_PHASE             0x0014
#define PP_BACK_COLOR            0x0018
#define OSD_CTRL                 0x0020
#define PIC_CTRL                 0x0028
#define PIC_ADDR                 0x002c
#define PIC_HEIGHT               0x0030
#define PIC_WIDTH                0x0034
#define SPP_CTRL                 0x0038
#define BUFF_CTRL1               0x005c
#define BUFF_CTRL2               0x0060
#define PHRASE                   0x0100

// bits define of the PP_CTRL register
#define BIT_PP_EN                0
#define BIT_VPP_FIELD_START      4
// bits define of the PP_ZOOM register
#define BIT_VPP_V_ZOOM           0
#define BIT_VPP_H_ZOOM           16
// bits define of the PP_SIZE register
#define BIT_VPP_WIDTH            0
#define BIT_VPP_HEIGHT           16
// bits define of the OSD_CTRL register
#define BIT_OSD_VISIBLE          0
// bits define of the PIC_CTRL register
#define BIT_PIC_VISIBLE          0
#define BIT_PIC_MODE             1
// bits define of the PIC_HEIGHT register
#define BIT_PIC_TOP              0
#define BIT_PIC_BOTTOM           16
// bits define of the PIC_WIDTH register
#define BIT_PIC_LEFT             0
#define BIT_PIC_RIGHT            16
// bits define of the SPP_CTRL register
#define BIT_SPP_MODE_EN          0
// bits define of the BUFF_CTRL2 register
#define BIT_BUFF_STATE_DELAY     22
// bits define of the BUFF_CTRL1 register
#define BIT_VPP_REQ_DATA_LEN     0
#define BIT_SPP_REQ_DATA_LEN     16


/*
 * Base Address :videodec control
 */
#define REG_BASE_dispctrl        (0x01030800 + GX_REG_VIRTUAL_BASE1)

#define VIDEO_ENABLE             0x00
// bits define of the VIDEO_ENABLE register
#define BIT_DISP_VIDEO_ENABLE_P0  0
#define BIT_DISP_VIDEO_ENABLE_P1  1


/*
 * Base Address :videodec
 */
#define REG_BASE_videodec        (0x0101c000 + GX_REG_VIRTUAL_BASE1)

#define VIDEO_CTRL               0x00
#define DECODE_SIZE              0x04    
#define DECODER_FORMAT           0x08

#define VIDEO_PIC_HEAD0          0x14

#define VIDEO_INT_EN             0x20
#define VIDEO_INT                0x24

#define VIDEO_ERROR              0x54
//    unsigned int    video_head_pos     ;   0x58
#define VIDEO_SWITCH_MODE        0x200  

// bits define of the VIDEO_INT_EN register	
#define BIT_VIDEO_INT_NEW_FRAME  5
#define BIT_VIDEO_INT_READY      13

// bits define of the VIDEO_CTRL register
#define BIT_PTS_FLAG               15
#define BIT_VIDEO_CTRL_DECODE_EN   13

// bits define of the VIDEO_SWITCH_MODE register
#define BIT_VIDEO_SET_SWITCH_MODE  0

// bits define of the VIDEO_ERROR register
#define BIT_VIDEO_ERROR_SLICE_RESTRICT         11

/*
 * Base Address :demux
 */
#define REG_BASE_DEMUX          (0x01500000+0x2000 + GX_REG_VIRTUAL_BASE1)

/*
 * Base Address :disp
 */
#define REG_BASE_disp            (0x01030000 + GX_REG_VIRTUAL_BASE1)

#define ESV_START_ADDR              0x0000
#define ESV_END_ADDR                0x0004
#define ESA_START_ADDR              0x0008
#define ESA_END_ADDR         	    0x000c
#define FRAME0_TOP_START_ADDR       0x0010
#define FRAME0_BOTTOM_START_ADDR    0x0014
#define FRAME1_TOP_START_ADDR       0x0018
#define FRAME1_BOTTOM_START_ADDR    0x001c
#define FRAME2_TOP_START_ADDR       0x0020
#define FRAME2_BOTTOM_START_ADDR    0x0024
#define PTS_CONFIG                  0x005c

#define DISP_STATUS                 0x006c

#define FRAME3_TOP_START_ADDR       0x007c
#define FRAME3_BOTTOM_START_ADDR    0x0080
//    unsigned int  fifo_empty                       ;  0x0084
#define FRAME_RATE_ADJ              0x0088
#define LITTLE_PIC_MODE             0x008c
#define FRAME0_P1_TOP_START_ADDR    0x0188
#define FRAME0_P1_BOTTOM_START_ADDR 0x018c
#define FRAME1_P1_TOP_START_ADDR    0x0190
#define FRAME1_P1_BOTTOM_START_ADDR 0x0194
#define FRAME2_P1_TOP_START_ADDR    0x0198
#define FRAME2_P1_BOTTOM_START_ADDR 0x019c
#define FRAME3_P1_TOP_START_ADDR    0x0200
#define FRAME3_P1_BOTTOM_START_ADDR 0x0204
#define DISP_FIFO                   0x2c0  
#define DISP_CONTROL                0x2c4  
#define PP_ENABLE                   0x2c8            
#define START_MASK                  0x2cc
#define FRAME_WB_FLAG0              0x2d0
#define FRAME_WB_FLAG1              0x2d4
#define ESV_CNT                     0x2d8  
#define FRAME_WB_FLAG2              0x2e0
#define FRAME_WB_FLAG3              0x2e4
#define BIT_DISP_PTS_CONFIG_ADJ_EN  0


#endif				/* __EMHWLIB_REGISTERS_TANGO15_H__ */

/* End of generated file ../emhwlib_hal/include/tango15/emhwlib_registers_tango15.h */
