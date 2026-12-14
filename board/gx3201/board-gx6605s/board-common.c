#include "board-common.h"

/* GX6605S uses DDR2 (extracted + live-validated from the box's own loader) */
#include "gx6605s_ddr2.h"
#include "gxhwlib_registers.h"

#define ARRAY_MAX_COUNT	1000
extern struct mulpin_config_s mulpin_table[];
extern struct gpio_entry_bootloader g_gpio_table[];

#define PINMUX_A	0xa030a13c
#define PINMUX_B	0xa030a140
#define PINMUX_C	0xa030a144
#define PINMUX_D	0xa030a148
#define PINMUX_CTRL	0xa030a14c

#define PINMUX_SET(sel, val) do {					\
	if ((sel) < 32)							\
		REG_SET_CLR_BIT(PINMUX_A, (sel), (val));		\
	else if ((sel) < 64)						\
		REG_SET_CLR_BIT(PINMUX_B, (sel) - 32, (val));		\
	else if ((sel) < 96)						\
		REG_SET_CLR_BIT(PINMUX_C, (sel) - 64, (val));		\
	else if ((sel) < 128)						\
		REG_SET_CLR_BIT(PINMUX_D, (sel) - 96, (val));		\
} while (0)

#define PINMUX_GET(sel)							\
	((sel) < 32 ? REG_GET_BIT(PINMUX_A, (sel)) :			\
	 (sel) < 64 ? REG_GET_BIT(PINMUX_B, (sel) - 32) :		\
	 (sel) < 96 ? REG_GET_BIT(PINMUX_C, (sel) - 64) :		\
	 (sel) < 128 ? REG_GET_BIT(PINMUX_D, (sel) - 96) : 0)

static int array_count;

void mulpin_init(void)
{
	int i;
	int pin126 = 0, pin127 = 0;
	unsigned char b0, b1, b2, act_fun;

	for (i = 0; i < ARRAY_MAX_COUNT; i++) {
		if ((mulpin_table[i].num & mulpin_table[i].sel0 & mulpin_table[i].sel1
			& mulpin_table[i].sel2 & mulpin_table[i].fun) == ARRAY_END_FLAG) {
			array_count = i;
			break;
		}
	}

	for (i = 0; i < array_count; i++) {
		if (mulpin_table[i].fun == NOT_CONFIG)
			continue;

		PINMUX_SET(mulpin_table[i].sel0, mulpin_table[i].fun & 0x1);
		PINMUX_SET(mulpin_table[i].sel1, (mulpin_table[i].fun & 0x2) >> 1);
		PINMUX_SET(mulpin_table[i].sel2, (mulpin_table[i].fun & 0x4) >> 2);

		if (mulpin_table[i].num == 126) {
			if (mulpin_table[i].fun == 2)
				pin126 = 1;
		} else if (mulpin_table[i].num == 127) {
			if (mulpin_table[i].fun == 2)
				pin127 = 1;
		}
	}

	if (pin126 && pin127)
		*(volatile unsigned int *)PINMUX_CTRL |= 1 << 27;

	for (i = 0; i < array_count; i++) {
		if (mulpin_table[i].fun == NOT_CONFIG)
			continue;

		b0 = PINMUX_GET(mulpin_table[i].sel0);
		b1 = PINMUX_GET(mulpin_table[i].sel1);
		b2 = PINMUX_GET(mulpin_table[i].sel2);
		if (mulpin_table[i].sel1 == MULPIN_INVALID_VALUE)
			b1 = 0;
		if (mulpin_table[i].sel2 == MULPIN_INVALID_VALUE)
			b2 = 0;
		act_fun = (b1 << 1) + b0 + (b2 << 2);
		if (act_fun != mulpin_table[i].fun)
			printf("mulpin config error:(chip_core_num=%d)config fun=%d, actual fun=%d.\n",
					mulpin_table[i].num, mulpin_table[i].fun, act_fun);
	}
}

void gpio_init(void)
{
	unsigned int i;
	unsigned int offs = 0;
	unsigned int entry_num = 0;
	unsigned int base = 0;
	struct gpio_sram_table *sram = (struct gpio_sram_table *)GPIO_SRAM_TABLE;
	struct gpio_entry_bootloader *sram_entry, *src;

	for (i = 0; i < ARRAY_MAX_COUNT; i++) {
		if ((g_gpio_table[i].vir_gpio & g_gpio_table[i].phy_gpio) == ARRAY_END_FLAG) {
			entry_num = i;
			break;
		}
	}

	sram->magic = GPIO_SRAM_MAGIC;
	sram->entry_num = entry_num;
	if (entry_num == 0)
		sram->valid = 0;
	else
		sram->valid = 1;

	for (i = 0, src = g_gpio_table, sram_entry = (struct gpio_entry_bootloader *)(sram + 1); i < entry_num; i++, src++, sram_entry++) {
		memcpy(sram_entry, src, sizeof(struct gpio_entry_bootloader));

		if (!g_gpio_table[i].config_valid)
			continue;

		if (g_gpio_table[i].phy_gpio < 32) {
			base = REG_BASE_gpio1;
			offs = g_gpio_table[i].phy_gpio;
		} else if (g_gpio_table[i].phy_gpio < 64) {
			base = REG_BASE_gpio2;
			offs = g_gpio_table[i].phy_gpio - 32;
		} else if (g_gpio_table[i].phy_gpio < 96) {
			base = REG_BASE_gpio3;
			offs = g_gpio_table[i].phy_gpio - 64;
		} else
			printf("file(%s) line(%d):gpio parameters error.\n", "board/gx6605s/board-common.c", 172);

		if (g_gpio_table[i].io_mode) {
			*(volatile unsigned int *)base |= 1 << offs;
			if (g_gpio_table[i].output_value)
				*(volatile unsigned int *)(base + 8) = 1 << offs;
			else
				*(volatile unsigned int *)(base + 12) = 1 << offs;
		}
	}
}

#define TS_CLK_REG	(*(volatile unsigned int *)0xa030a174)
#define TS_CFG_REG	(*(volatile unsigned int *)0xa40036d4)

int gx_ts_config(int ts_port, int enable, int pin_sel, int clk_pol, int valid_pol, int sync_pol, int mode)
{
	if (ts_port == 1) {
		if (enable) {
			TS_CLK_REG |= 1 << 11;
			if (mode == 1)
				TS_CLK_REG &= ~(1 << 14);
			else if (mode == 0)
				TS_CLK_REG |= 1 << 14;
			TS_CFG_REG &= ~(7 << 24);
			TS_CFG_REG |= pin_sel << 24;
			TS_CFG_REG |= 1 << 9;
		} else
			TS_CFG_REG &= ~(1 << 9);
		if (clk_pol)
			TS_CFG_REG &= ~(1 << 1);
		else
			TS_CFG_REG |= 1 << 1;
		if (valid_pol)
			TS_CFG_REG &= ~(1 << 13);
		else
			TS_CFG_REG |= 1 << 13;
		if (sync_pol)
			TS_CFG_REG |= 1 << 5;
		else
			TS_CFG_REG &= ~(1 << 5);
	} else if (ts_port == 2) {
		if (enable) {
			TS_CLK_REG |= 1 << 12;
			if (mode == 1)
				TS_CLK_REG &= ~(1 << 15);
			else if (mode == 0)
				TS_CLK_REG |= 1 << 15;
			TS_CFG_REG &= ~(7 << 28);
			TS_CFG_REG |= pin_sel << 28;
			TS_CFG_REG |= 1 << 10;
		} else
			TS_CFG_REG &= ~(1 << 10);
		if (clk_pol)
			TS_CFG_REG &= ~(1 << 2);
		else
			TS_CFG_REG |= 1 << 2;
		if (valid_pol)
			TS_CFG_REG &= ~(1 << 14);
		else
			TS_CFG_REG |= 1 << 14;
		if (sync_pol)
			TS_CFG_REG |= 1 << 6;
		else
			TS_CFG_REG &= ~(1 << 6);
	} else if (ts_port == 3) {
		if (enable) {
			TS_CLK_REG |= 1 << 13;
			if (mode == 1)
				TS_CLK_REG &= ~(1 << 16);
			else if (mode == 0)
				TS_CLK_REG |= 1 << 16;
			TS_CFG_REG &= ~(7 << 20);
			TS_CFG_REG |= pin_sel << 20;
			TS_CFG_REG |= 1 << 8;
		} else
			TS_CFG_REG &= ~(1 << 8);
		if (clk_pol)
			TS_CFG_REG &= ~(1 << 0);
		else
			TS_CFG_REG |= 1 << 0;
		if (valid_pol)
			TS_CFG_REG &= ~(1 << 12);
		else
			TS_CFG_REG |= 1 << 12;
		if (sync_pol)
			TS_CFG_REG |= 1 << 4;
		else
			TS_CFG_REG &= ~(1 << 4);
	} else {
		printf("ts_port=%d not support, please input 1/2/3.\n", ts_port);
		return -1;
	}

	return 0;
}

unsigned int g_vdac_gain0;
unsigned int g_vdac_gain1;

void gx_video_dac_init(void)
{
	*(volatile unsigned int *)0xa4904000 &= ~(0x1f << 25);
	*(volatile unsigned int *)0xa4904000 |= g_vdac_gain0 << 25;
	*(volatile unsigned int *)0xa4904000 &= ~(0x1f << 17);
	*(volatile unsigned int *)0xa4904000 |= 0 << 17;
	*(volatile unsigned int *)0xa4804000 &= ~(0x1f << 25);
	*(volatile unsigned int *)0xa4804000 |= g_vdac_gain1 << 25;
	*(volatile unsigned int *)0xa4804070 &= ~(0xff << 16);
	*(volatile unsigned int *)0xa4804070 |= 0x10 << 16;
	*(volatile unsigned int *)0xa4800140 = 0;
	*(volatile unsigned int *)0xa4800144 = 0;
	*(volatile unsigned int *)0xa4800148 = 0x10000;
	*(volatile unsigned int *)0xa480014c = 0;
}

/* denali_config.c / h5tq2g63bfr_h9.c */
unsigned int DENALI_CONFIG_CTL[155] __attribute__((section(".sram"))) = {
	DENALI_CTL_00_DATA,
	DENALI_CTL_01_DATA,
	DENALI_CTL_02_DATA,
	DENALI_CTL_03_DATA,
	DENALI_CTL_04_DATA,
	DENALI_CTL_05_DATA,
	DENALI_CTL_06_DATA,
	DENALI_CTL_07_DATA,
	DENALI_CTL_08_DATA,
	DENALI_CTL_09_DATA,
	DENALI_CTL_10_DATA,
	DENALI_CTL_11_DATA,
	DENALI_CTL_12_DATA,
	DENALI_CTL_13_DATA,
	DENALI_CTL_14_DATA,
	DENALI_CTL_15_DATA,
	DENALI_CTL_16_DATA,
	DENALI_CTL_17_DATA,
	DENALI_CTL_18_DATA,
	DENALI_CTL_19_DATA,
	DENALI_CTL_20_DATA,
	DENALI_CTL_21_DATA,
	DENALI_CTL_22_DATA,
	DENALI_CTL_23_DATA,
	DENALI_CTL_24_DATA,
	DENALI_CTL_25_DATA,
	DENALI_CTL_26_DATA,
	DENALI_CTL_27_DATA,
	DENALI_CTL_28_DATA,
	DENALI_CTL_29_DATA,
	DENALI_CTL_30_DATA,
	DENALI_CTL_31_DATA,
	DENALI_CTL_32_DATA,
	DENALI_CTL_33_DATA,
	DENALI_CTL_34_DATA,
	DENALI_CTL_35_DATA,
	DENALI_CTL_36_DATA,
	DENALI_CTL_37_DATA,
	DENALI_CTL_38_DATA,
	DENALI_CTL_39_DATA,
	DENALI_CTL_40_DATA,
	DENALI_CTL_41_DATA,
	DENALI_CTL_42_DATA,
	DENALI_CTL_43_DATA,
	DENALI_CTL_44_DATA,
	DENALI_CTL_45_DATA,
	DENALI_CTL_46_DATA,
	DENALI_CTL_47_DATA,
	DENALI_CTL_48_DATA,
	DENALI_CTL_49_DATA,
	DENALI_CTL_50_DATA,
	DENALI_CTL_51_DATA,
	DENALI_CTL_52_DATA,
	DENALI_CTL_53_DATA,
	DENALI_CTL_54_DATA,
	DENALI_CTL_55_DATA,
	DENALI_CTL_56_DATA,
	DENALI_CTL_57_DATA,
	DENALI_CTL_58_DATA,
	DENALI_CTL_59_DATA,
	DENALI_CTL_60_DATA,
	DENALI_CTL_61_DATA,
	DENALI_CTL_62_DATA,
	DENALI_CTL_63_DATA,
	DENALI_CTL_64_DATA,
	DENALI_CTL_65_DATA,
	DENALI_CTL_66_DATA,
	DENALI_CTL_67_DATA,
	DENALI_CTL_68_DATA,
	DENALI_CTL_69_DATA,
	DENALI_CTL_70_DATA,
	DENALI_CTL_71_DATA,
	DENALI_CTL_72_DATA,
	DENALI_CTL_73_DATA,
	DENALI_CTL_74_DATA,
	DENALI_CTL_75_DATA,
	DENALI_CTL_76_DATA,
	DENALI_CTL_77_DATA,
	DENALI_CTL_78_DATA,
	DENALI_CTL_79_DATA,
	DENALI_CTL_80_DATA,
	DENALI_CTL_81_DATA,
	DENALI_CTL_82_DATA,
	DENALI_CTL_83_DATA,
	DENALI_CTL_84_DATA,
	DENALI_CTL_85_DATA,
	DENALI_CTL_86_DATA,
	DENALI_CTL_87_DATA,
	DENALI_CTL_88_DATA,
	DENALI_CTL_89_DATA,
	DENALI_CTL_90_DATA,
	DENALI_CTL_91_DATA,
	DENALI_CTL_92_DATA,
	DENALI_CTL_93_DATA,
	DENALI_CTL_94_DATA,
	DENALI_CTL_95_DATA,
	DENALI_CTL_96_DATA,
	DENALI_CTL_97_DATA,
	DENALI_CTL_98_DATA,
	DENALI_CTL_99_DATA,
	DENALI_CTL_100_DATA,
	DENALI_CTL_101_DATA,
	DENALI_CTL_102_DATA,
	DENALI_CTL_103_DATA,
	DENALI_CTL_104_DATA,
	DENALI_CTL_105_DATA,
	DENALI_CTL_106_DATA,
	DENALI_CTL_107_DATA,
	DENALI_CTL_108_DATA,
	DENALI_CTL_109_DATA,
	DENALI_CTL_110_DATA,
	DENALI_CTL_111_DATA,
	DENALI_CTL_112_DATA,
	DENALI_CTL_113_DATA,
	DENALI_CTL_114_DATA,
	DENALI_CTL_115_DATA,
	DENALI_CTL_116_DATA,
	DENALI_CTL_117_DATA,
	DENALI_CTL_118_DATA,
	DENALI_CTL_119_DATA,
	DENALI_CTL_120_DATA,
	DENALI_CTL_121_DATA,
	DENALI_CTL_122_DATA,
	DENALI_CTL_123_DATA,
	DENALI_CTL_124_DATA,
	DENALI_CTL_125_DATA,
	DENALI_CTL_126_DATA,
	DENALI_CTL_127_DATA,
	DENALI_CTL_128_DATA,
	DENALI_CTL_129_DATA,
	DENALI_CTL_130_DATA,
	DENALI_CTL_131_DATA,
	DENALI_CTL_132_DATA,
	DENALI_CTL_133_DATA,
	DENALI_CTL_134_DATA,
	DENALI_CTL_135_DATA,
	DENALI_CTL_136_DATA,
	DENALI_CTL_137_DATA,
	DENALI_CTL_138_DATA,
	DENALI_CTL_139_DATA,
	DENALI_CTL_140_DATA,
	DENALI_CTL_141_DATA,
	DENALI_CTL_142_DATA,
	DENALI_CTL_143_DATA,
	DENALI_CTL_144_DATA,
	DENALI_CTL_145_DATA,
	DENALI_CTL_146_DATA,
	DENALI_CTL_147_DATA,
	DENALI_CTL_148_DATA,
	DENALI_CTL_149_DATA,
	DENALI_CTL_150_DATA,
	DENALI_CTL_151_DATA,
	DENALI_CTL_152_DATA,
	DENALI_CTL_153_DATA,
	DENALI_CTL_154_DATA
};

unsigned int DENALI_CONFIG_PHY[26]  __attribute__((section(".sram"))) = {
	DENALI_PHY_00_DATA , // DEN_PHY_DQ_TIMING_REG_0      : RW : 0 : 32 :=0x26272627
	DENALI_PHY_01_DATA , // DEN_PHY_DQS_TIMING_REG_0     : RW : 0 : 32 :=0x263a263a
	DENALI_PHY_02_DATA , // DEN_PHY_GATE_LPBK_CTRL_REG_0 : RW : 0 : 32 :=0x00d90060
	DENALI_PHY_03_DATA , // PHY_DLL_MASTER_CTRL_REG_0    : RW : 0 : 32 :=0x000000ff
	DENALI_PHY_04_DATA , // PHY_DLL_SLAVE_CTRL_REG_0     : RW : 0 : 32 :=0x25282528
	DENALI_PHY_05_DATA , // DEN_PHY_OBS_REG_0_0          : RD : 0 : 32 :=0x00000000
	DENALI_PHY_06_DATA , // DEN_PHY_DQ_TIMING_REG_1      : RW : 0 : 32 :=0x26272627
	DENALI_PHY_07_DATA , // DEN_PHY_DQS_TIMING_REG_1     : RW : 0 : 32 :=0x263a263a
	DENALI_PHY_08_DATA , // DEN_PHY_GATE_LPBK_CTRL_REG_1 : RW : 0 : 32 :=0x00d90060
	DENALI_PHY_09_DATA , // PHY_DLL_MASTER_CTRL_REG_1    : RW : 0 : 32 :=0x000000ff
	DENALI_PHY_10_DATA , // PHY_DLL_SLAVE_CTRL_REG_1     : RW : 0 : 32 :=0x25282528
	DENALI_PHY_11_DATA , // DEN_PHY_OBS_REG_0_1          : RD : 0 : 32 :=0x00000000
	DENALI_PHY_12_DATA , // DEN_PHY_DQ_TIMING_REG_2      : RW : 0 : 32 :=0x26272627
	DENALI_PHY_13_DATA , // DEN_PHY_DQS_TIMING_REG_2     : RW : 0 : 32 :=0x263a263a
	DENALI_PHY_14_DATA , // DEN_PHY_GATE_LPBK_CTRL_REG_2 : RW : 0 : 32 :=0x00d90060
	DENALI_PHY_15_DATA , // PHY_DLL_MASTER_CTRL_REG_2    : RW : 0 : 32 :=0x000000ff
	DENALI_PHY_16_DATA , // PHY_DLL_SLAVE_CTRL_REG_2     : RW : 0 : 32 :=0x25282528
	DENALI_PHY_17_DATA , // DEN_PHY_OBS_REG_0_2          : RD : 0 : 32 :=0x00000000
	DENALI_PHY_18_DATA , // DEN_PHY_DQ_TIMING_REG_3      : RW : 0 : 32 :=0x26272627
	DENALI_PHY_19_DATA , // DEN_PHY_DQS_TIMING_REG_3     : RW : 0 : 32 :=0x263a263a
	DENALI_PHY_20_DATA , // DEN_PHY_GATE_LPBK_CTRL_REG_3 : RW : 0 : 32 :=0x00d90060
	DENALI_PHY_21_DATA , // PHY_DLL_MASTER_CTRL_REG_3    : RW : 0 : 32 :=0x000000ff
	DENALI_PHY_22_DATA , // PHY_DLL_SLAVE_CTRL_REG_3     : RW : 0 : 32 :=0x25282528
	DENALI_PHY_23_DATA , // DEN_PHY_OBS_REG_0_3          : RD : 0 : 32 :=0x00000000
	DENALI_PHY_24_DATA , // DEN_PHY_CTRL_REG             : RW : 0 : 32 :=0x00004004
	DENALI_PHY_25_DATA , // DEN_PHY_PAD_TSEL_REG         : RW : 0 : 32 :=0x00010101
};


extern int show_jpeg_par_init(unsigned char *jpeg_buf, unsigned int jpeg_size, enum cvbs_mode_enum cvbs_mode, enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode);
extern void vpu_svpu_hdmi_init(void);
extern enum cvbs_mode_enum g_cvbs_mode;
extern enum ypbpr_hdmi_mode_enum g_ypbpr_hdmi_mode;

void board_late_init(void)
{
	/* bring up the video output at boot. the stock loader only does this from
	   gx_show_logo, which is gated on a LOGO partition this board does not have.
	   show_jpeg_par_init selects the DVE table and vout mode, vpu_svpu_hdmi_init
	   programs the clocks, DVE and HDMI PHY. no jpeg decode, so the raster is
	   blank but the sink locks. */
	printf("hdmi: init 1080p60 ...\n");
	show_jpeg_par_init(0, 0, g_cvbs_mode, g_ypbpr_hdmi_mode);
	vpu_svpu_hdmi_init();
	printf("hdmi: init done\n");
}

void board_early_init(void)
{
}
