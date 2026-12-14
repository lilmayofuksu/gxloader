#include "gx3201_jpeg.h"
#include "stdio.h"
#include "io.h"
#include "string.h"
#include "rtc.h"
#include "cpu_config.h"
#include "gx_api.h"

static u32 *p_vpu_init = NULL;
static u32 *p_svpu_init = NULL;
static u32 vpu_init_cnt = 0;
static u32 svpu_init_cnt = 0;
static int svpu_mode = 0;
static GxVideoOutProperty_Mode vpu_hdmi_vout_mode = 0;
static volatile struct config_regs *gx3201_config_reg = (void *)CONFIG_BASE_MMU;
static volatile Gx3201VpuReg *gx3201vpu_reg  = (void *)VPU_BASE_ADDR;
static volatile Gx3201SvpuReg *gx3201svpu_reg = (void*)SVPU_BASE_ADDR;
static unsigned int gx3201_hdmi_out_mode = HDMI_RGB_OUT;
static DecoderParameter g_dec_par;
static DecoderParameter *p_dec_par = &g_dec_par;

static unsigned int pp_phase[] = {
	0x10909010,0x00ff0100,0x01ff0200,0x02ff0300,
	0x03ff0400,0x04ff0500,0x05fe0700,0x06fe0800,
	0x07fd0a00,0x07fc0b00,0x08fc0c00,0x09fb0e00,
	0x09fa1001,0x0af91201,0x0bf81401,0x0bf71501,
	0x0cf61701,0x0cf51801,0x0df41b02,0x0df31c02,
	0x0ef11f02,0x0ef02002,0x0fef2303,0x0fed2503,
	0x10ec2703,0x10ea2903,0x10e92b04,0x10e72d04,
	0x11e53004,0x11e33305,0x11e13505,0x11df3705,
	0x12de3a06,0x12dc3c06,0x12da3e06,0x12d74106,
	0x12d54407,0x12d34607,0x12d14807,0x12cf4b08,
	0x12cd4d08,0x12ca5008,0x12c85309,0x12c65509,
	0x12c35809,0x12c15b0a,0x12bf5d0a,0x12bc600a,
	0x12ba630b,0x12b7660b,0x12b5680b,0x12b26b0b,
	0x12b06e0c,0x12ad710c,0x12aa750d,0x11a8760d,
	0x11a5790d,0x11a27d0e,0x11a07f0e,0x119d820e,
	0x109a840e,0x1098870f,0x10958a0f,0x10928d0f,
};

/////////////////////  CVBS PAL/NTSC  /////////////////////
#ifdef ENABLE_PAL
static unsigned int gx3201_dve_pal_bdghi[] = {
	0x00010000, 0x00000000, 0x0097D47E, 0x001AE677,
	0x00781E13, 0x00F09618, 0x25D03940, 0x21C39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x69973F3F, 0x00013F37, 0x00000000, 0x00000098,
	0x00000000, 0x00000000, 0x000000D7, 0x00000000,
	0x00002C22, 0x008004B0, 0x0003F2E0, 0x06400000,
	0x00000018, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xAAAAAAAA, 0x000000A9,
	0x00000000, 0x0001FFFF, 0x10002000, 0x40826083,
	0xA082B082, 0xD082F000, 0x0026135F, 0x00002093,
	0x028506BF, 0x00001096, 0x0000002C, 0x00025625,
	0x00004AC4, 0x0000A935, 0x000A726E, 0x0009BA70,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08A8F20D,
	0x08A8F20D, 0x08A8F20D, 0x1705C170, 0x00000180
};
#endif

#ifdef ENABLE_PAL_M
static unsigned int gx3201_dve_pal_m[] = {
	0x00010001, 0x00000000, 0x009de17e, 0x001A2671,
	0x00781e13, 0x00b0a610, 0x25d05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6b953c47, 0x00004737, 0x00000000, 0x00000089,
	0x00000000, 0x00000000, 0x000000c2, 0x00000000,
	0x00002C22, 0x008004b0, 0x0003F2E0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0026135F, 0x00002093,
	0xa000b083, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x00007901, 0x0008c208, 0x0008320b,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x00000180
};
#endif

#ifdef ENABLE_PAL_N
static unsigned int gx3201_dve_pal_n[] = {
	0x00010002, 0x00000000, 0x0097d47e, 0x001AE677,
	0x00781e13, 0x00b0a610, 0x25d05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x69973C47, 0x00003F37, 0x00000000, 0x00000089,
	0x00000000, 0x00000000, 0x000000c2, 0x00000000,
	0x00002C22, 0x008004b0, 0x0003F2E0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0026135F, 0x00002093,
	0x028506BF, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x0000A935, 0x000A726E, 0x0009BA70,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x00000187
};
#endif

#ifdef ENABLE_PAL_NC
static unsigned int gx3201_dve_pal_nc[] = {
	0x00010003, 0x00000000, 0x0097da7e, 0x001AE677,
	0x00781e13, 0x00b0a610, 0x25d05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x69973F3F, 0x00003F37, 0x00000000, 0x00000089,
	0x00000000, 0x00000000, 0x000000c2, 0x00000000,
	0x00002C22, 0x008004b0, 0x0003F2E0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0026135F, 0x00002093,
	0x028506BF, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x0000A935, 0x000A726E, 0x0009BA70,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x00000187
};
#endif

#ifdef ENABLE_NTSC_M
static unsigned int gx3201_dve_ntsc_m[] = {
	0x00010004, 0x00000000, 0x0090d47e, 0x0017a65d,//0x001A2671,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x0004b800, 0x00000000,
	0x64803c47, 0x00003f37, 0x00000000, 0x0000008e,
	0x00000000, 0x00000000, 0x000000c6, 0x00000000,
	0x00002C22, 0x008004B0, 0x0003D2D8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x001FA359, 0x00002093,
	0x028506B3, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x00007901, 0x0008C208, 0x0008320B,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x00000187
};
#endif

#ifdef ENABLE_NTSC_443
static unsigned int gx3201_dve_ntsc_443[] = {
	0x00010005, 0x00000000, 0x0090c67e, 0x001A2671,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x0004b800, 0x00000000,
	0x64803c47, 0x00003f37, 0x00000000, 0x0000008e,
	0x00000000, 0x00000000, 0x000000c6, 0x00000000,
	0x00002C22, 0x008004B0, 0x0003D2D8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x001FA359, 0x00002093,
	0x028506B3, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x00007901, 0x0008C208, 0x0008320B,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x00000187
};
#endif

/////////////////////  YPbPr/HDMI  /////////////////////
#ifdef ENABLE_YPBPR_HDMI_480I
static unsigned int gx3201_dve_ycbcr_480i[] = {
	0x14010004, 0x00000000, 0x0097D47E, 0x0015c64f,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x00003f37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002F22, 0x008004B0, 0x0003D2D8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x001FA359, 0x00002093,
	0x028506B3, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x00007901, 0x0008C208, 0x0008320B,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_576I
static unsigned int gx3201_dve_ycbcr_576i[] = {
	0x14010000, 0x00000000, 0x0097D47E, 0x00182661,//0x001BE67F
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x00003f37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002F22, 0x008004B0, 0x0003F2E0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0026135f, 0x00002093,
	0x028506BF, 0x00001096, 0x0000002c, 0x00025625,
	0x00004AC4, 0x0000a935, 0x000a726e, 0x0009ba70,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0xC00001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_480P
static unsigned int gx3201_dve_ypbpr_480p[] = {
	0x14010008, 0x00000000, 0x0097D43F, 0x00162651,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x00003f37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00003810, 0x008004B0, 0x0207e5b0, 0x06400000,//0x0081f2d8
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x001fa359, 0x00002093,
	0x028506b3, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x00011A02, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_576P
static unsigned int gx3201_dve_ypbpr_576p[] = {
	0x14010009, 0x00000000, 0x0097D43F, 0x00188664,//0x001B867C
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x00003f37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x0000341b, 0x008004B0, 0x0207e5C0, 0x06400000,//0x0081f2e0
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0026135f, 0x00002093,
	0x028506bf, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x00014267, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_720P_50HZ
static unsigned int gx3201_dve_ypbpr_720p_50hz[] = {
	0x1405000D, 0x00000000, 0x0097D40A, 0x0042cc16,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00001d12, 0x00a584B0, 0x0207e671, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x002E87BB, 0x00002093,
	0x02850F77, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x0000C2E7, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_720P_60HZ
static unsigned int gx3201_dve_ypbpr_720p_60hz[] = {
	0x1405000D, 0x00000000, 0x0097D40A, 0x0042cc16,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00001d12, 0x00a584B0, 0x0207e62C, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x002E8671, 0x00002093,
	0x02850CE3, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x0000C2E7, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080I_50HZ
static unsigned int gx3201_dve_ypbpr_1080i_50hz[] = {
	0x14050006, 0x00000000, 0x0097D40A, 0x002e1070,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00003129, 0x00aC04B0, 0x0207e83E, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0045Aa4f, 0x00002093,
	0x058B149F, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x00009A2E, 0x00123461, 0x00119464,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080I_60HZ
static unsigned int gx3201_dve_ypbpr_1080i_60hz[] = {
	0x14050006, 0x00000000, 0x0097D40A, 0x002e1070,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00003129, 0x00aC04B0, 0x0207e83E, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0045A897, 0x00002093,
	0x058B112D, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x00009A2E, 0x00123461, 0x00119464,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080P_50HZ
static unsigned int gx3201_dve_ypbpr_1080p_50hz[] = {
	0x1405000E, 0x00000000, 0x0097D40A, 0x00190848,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00001612, 0x008B04B0, 0x0081F436, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0045F527, 0x00002093,
	0x02C58a4f, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x0001445F, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080P_60HZ
static unsigned int gx3201_dve_ypbpr_1080p_60hz[] = {
	0x1405000E, 0x00000000, 0x0097D40A, 0x00190848,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00001612, 0x008B04B0, 0x0081F436, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x0045F44B, 0x00002093,
	0x02C58897, 0x00001096, 0x04000024, 0x00025625,
	0x00004AC4, 0x0001445F, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x08a8f20d,
	0x08a8f20d, 0x08a8f20d, 0x1705c170, 0x000001c7
};
#endif

static void WRITE_REG(u32 reg,u32 value,u32 width,u32 offset)
{
	unsigned int result;
	unsigned int original;
	unsigned int mask;
	unsigned int value_masked;

	original = *(volatile unsigned int *)reg;

	if(width==32)
	{
		mask = 0xffffffff;
	}
	else
	{
		mask = (1<<width)-1;
	}
	value_masked = value&mask;
	result = (original & (~(mask<<offset))) | (value_masked<<offset);

	*(volatile unsigned int *)reg = result;
}

static u32 READ_REG(u32 reg, u32 width, u32 offset)
{
	unsigned int result;
	unsigned int original;
	unsigned int mask;
	unsigned int mask_shifted;

	original = *(volatile unsigned int *)reg;
	if (width == 32)
		mask = 0xffffffff;
	else
		mask = (1 << width) - 1;

	mask_shifted = mask << offset;
	result = (original & mask_shifted) >> offset;

	return result;
}

static void Gx3201_Vpu_SetBufferStateDelay(int v)
{
        VPU_SET_BUFF_STATE_DELAY(gx3201vpu_reg->rBUFF_CTRL2, v);
}

static void config_videoout_ClockDIVConfig(unsigned int clock, unsigned int div)
{
        if (div)
                REG_SET_BIT(&(gx3201_config_reg->cfg_clk), clock);
        else
                REG_CLR_BIT(&(gx3201_config_reg->cfg_clk), clock);
}

static void config_videoout_ClockSourceSel(unsigned int clock, unsigned int source)
{
        if (source)
                REG_SET_BIT(&(gx3201_config_reg->cfg_source_sel), clock);
        else
                REG_CLR_BIT(&(gx3201_config_reg->cfg_source_sel), clock);
}

static void Gx3201_Vpu_GetScanInfo(int *scan_line, int *top)
{
        int tmp = REG_GET_VAL(&(gx3201vpu_reg->rSCAN_LINE));
        *scan_line = tmp & 0x7ff;
        *top       = tmp & 0x800;
}

static void hdmi_write(unsigned char addr, unsigned char data)
{
        if(addr==0x0) {
                //R/W System control reg address 0x00
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 0);     //clock =1
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff << 11), 0, 11);   //address=0x00
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff <<  3), data, 3);//write data
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 0);     //clock =0
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=1
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 0);     //clock =1
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 0);     //clock =0
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=0
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 0);     //clock =1
        }
        else {
                //R/W System control reg address 0x01~0xff
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff << 11), addr, 11);  // address
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff << 11), addr, 11);  // address
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff << 11), addr, 11);  // address
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff << 11), addr, 11);  // address
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff <<  3), data,  3);  // write data
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff <<  3), data,  3);  // write data
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff <<  3), data,  3);  // write data
                REG_SET_FIELD(&gx3201_config_reg->cfg_hdmi_sel, (0xff <<  3), data,  3);  // write data
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=1
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=1
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=1
                REG_SET_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=1
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=0
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=0
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=0
                REG_CLR_BIT  (&gx3201_config_reg->cfg_hdmi_sel, 1);     //we=0
        }
}

unsigned char hdmi_read(unsigned char addr)
{
	unsigned char read_val;

	//if(addr==0x0) {
		//R/W System control reg address 0x00
	//	REG_SET_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 0);	//clock =1
	//	REG_SET_FIELD(&(gx3201_config_reg->cfg_hdmi_sel), (0xff<<11), 0, 11);	//address=0x00
	//	REG_CLR_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 0);	//clock =0
	//	REG_CLR_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 1);	//we=0
	//	REG_SET_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 0);	//clock =1
	//}
	//R/W System control reg address 0x0a
	//else
	if(addr!=0x80) {
		//read
		REG_SET_FIELD(&(gx3201_config_reg->cfg_hdmi_sel), (0xff<<11), addr, 11);	//address
		REG_SET_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 2);	//edid=1
		REG_CLR_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 2);	//edid=0
	}
	else {
		//R/W System control reg address 0x80
		REG_SET_FIELD(&(gx3201_config_reg->cfg_hdmi_sel), (0xff<<11), 0x80, 11);	//address=0x80
		REG_SET_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 2);	//edid=1
		REG_CLR_BIT(&(gx3201_config_reg->cfg_hdmi_sel), 2);	//edid=0
	}

	read_val = (unsigned char)(REG_GET_VAL(&(gx3201_config_reg->cfg_hdmi_base)));

	return read_val;
}

static void gx3201_hdmi_mode_select(void)
{
        hdmi_write(0x00,0x2c);
        gx_rtc_delay_ms(2);
        hdmi_write(0x00,0x20);
        gx_rtc_delay_ms(2);
}

void gx3201_hdmi_audioout_set(unsigned int audio_source)
{
	if(audio_source==0)
	{
		// AUDIO_OUT_SPEAKER
		hdmi_write(0x01,0x00);
		hdmi_write(0x02,0x10);// 32khz:0x10 || 44.1khz:0x18 || 48khz:0x18
		hdmi_write(0x03,0x00);// 32khz:0x00 || 44.1khz:0x80 || 48khz:0x00
		hdmi_write(0x0a,0x00);// mclk select & 256fs  //4-3bit I2S:0x0 || spdif:0x1
		// 2-0bit I2S_256fs:0x05 || I2S_384fs:0x06  || I2S_512fs:0x07
		hdmi_write(0x0b,0x40);
		hdmi_write(0x0c,0x04);// 1-0bit i2s:0||right:1||left:2
		// 5-2bit 0x1:up to 2ch ||0x3 :up to 4ch ||0x7 :up to 6ch ||0xf :up to 8ch
		hdmi_write(0x0d,0x00);//valid dsd input
		hdmi_write(0x10,0x00);//no swap
		hdmi_write(0x11,0x0d);//v_bit=0;orign freq not define
		hdmi_write(0x12,0x00);
		hdmi_write(0x13,0x00);
		hdmi_write(0x14,0x0b);// max word length 24,current valid 24
		// 3-0bit 16bit:0x2 || 18bit:0x4 || 20bit:0xa || 24bit:0xb
		hdmi_write(0x15,(hdmi_read(0x15)&0x0f)|0x30);// sample frequence 32K
		//7:4bit  32khz:0x3 || 44.1khz:0x0 || 48khz:0x2 || 96khz:0xa
	}
}

static int hdmi_video_set_mode(GxVideoOutProperty_Mode vout_mode)
{
        int hdmi_mode = -1;

        if (gx3201_hdmi_out_mode & HDMI_RGB_OUT)
                hdmi_mode = HDMI_RGB_OUT;
        else if (gx3201_hdmi_out_mode & HDMI_YUV_422)
                hdmi_mode = HDMI_YUV_422;
        else if (gx3201_hdmi_out_mode & HDMI_YUV_444)
                hdmi_mode = HDMI_YUV_444;

        switch(hdmi_mode)
        {
                case HDMI_RGB_OUT:

#if (defined(ENABLE_YPBPR_HDMI_480I) || defined(ENABLE_YPBPR_HDMI_576I))
                        if ((GXAV_VOUT_HDMI_480I == vout_mode) ||
                                (GXAV_VOUT_HDMI_576I == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x00);
                                hdmi_write(0x65, 0x00);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0x35);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa4);
                                hdmi_write(0xd4, 0x10);
                                hdmi_write(0x3b, 0x01);
                        }
                        else
#endif
#if (defined(ENABLE_YPBPR_HDMI_576P) || defined(ENABLE_YPBPR_HDMI_720P_50HZ) || \
	defined(ENABLE_YPBPR_HDMI_720P_50HZ) || defined(ENABLE_YPBPR_HDMI_1080I_50HZ))
			if ((GXAV_VOUT_HDMI_480P == vout_mode) ||
                                        (GXAV_VOUT_HDMI_576P == vout_mode) ||
                                        (GXAV_VOUT_HDMI_720P_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_720P_60HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080I_50HZ == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x00);
                                hdmi_write(0x65, 0x00);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0x37);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa5);
                                hdmi_write(0xd4, 0x00);
                                hdmi_write(0x3b, 0x01);
                        }
                        else
#endif
#if (defined(ENABLE_YPBPR_HDMI_1080I_60HZ) || defined(ENABLE_YPBPR_HDMI_1080P_50HZ) || \
	defined(ENABLE_YPBPR_HDMI_1080P_60HZ))
			if ((GXAV_VOUT_HDMI_1080I_60HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080P_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080P_60HZ == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x00);
                                hdmi_write(0x65, 0x58);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0x37);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa5);
                                hdmi_write(0xd4, 0x00);
                                hdmi_write(0x3b, 0x01);
                        }
#endif
                        break;
#if 0	//reserved
                case HDMI_YUV_444:
                        if ((GXAV_VOUT_HDMI_480I == vout_mode) ||
                                (GXAV_VOUT_HDMI_576I == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x40);
                                hdmi_write(0x65, 0x98);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0x75);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa0);
                                hdmi_write(0xd4, 0x10);
                                hdmi_write(0x3b, 0x00);
                        }
                        else if ((GXAV_VOUT_HDMI_480P == vout_mode) ||
                                        (GXAV_VOUT_HDMI_576P == vout_mode) ||
                                        (GXAV_VOUT_HDMI_720P_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_720P_60HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080I_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080I_60HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080P_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080P_60HZ == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x40);
                                hdmi_write(0x65, 0x98);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0x77);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa1);
                                hdmi_write(0xd4, 0x00);
                                hdmi_write(0x3b, 0x00);
                        }
                        break;
                case HDMI_YUV_422:
                        if ((GXAV_VOUT_HDMI_480I == vout_mode) ||
                                (GXAV_VOUT_HDMI_576I == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x20);
                                hdmi_write(0x65, 0x98);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0xb5);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa0);
                                hdmi_write(0xd4, 0x10);
                                hdmi_write(0x3b, 0x00);
                        }
                        else if ((GXAV_VOUT_HDMI_480P == vout_mode) ||
                                        (GXAV_VOUT_HDMI_576P == vout_mode) ||
                                        (GXAV_VOUT_HDMI_720P_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_720P_60HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080I_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080I_60HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080P_50HZ == vout_mode) ||
                                        (GXAV_VOUT_HDMI_1080P_60HZ == vout_mode)) {
                                // TV
                                hdmi_write(0x64, 0x20);
                                hdmi_write(0x65, 0x98);
                                // HDMI内部处理
                                hdmi_write(0x15, 0x00);
                                hdmi_write(0x16, 0xb7);
                                hdmi_write(0x17, 0x22);
                                hdmi_write(0xd3, 0xa1);
                                hdmi_write(0xd4, 0x00);
                                hdmi_write(0x3b, 0x00);
                        }
                        break;
#endif
                default:
			printf("%s failed:not support.\n", __func__);
                        break;
        }

        return 0;
}

void gx3201_hdmi_videoout_set(GxVideoOutProperty_Mode vout_mode)
{
	struct vmode_data {
		int vout_mode;
		int values[17][2];
	};

#ifdef ENABLE_YPBPR_HDMI_480I
	static struct vmode_data HDMI_480I = {
		.vout_mode = GXAV_VOUT_HDMI_480I,
		.values = {
			{0x66, 0x10},
			{0x67, 0x06},
			{0x68, 0x01},
			{0x30, 0x33},
			{0x31, 0xb4},
			{0x32, 0x06},
			{0x33, 0x14},
			{0x34, 0x01},
			{0x35, 0xee},
			{0x36, 0x00},
			{0x37, 0x7c},
			{0x38, 0x00},
			{0x39, 0x0d},
			{0x3a, 0x02},
			{0x3d, 0x16},
			{0x3e, 0x15},
			{0x3f, 0x03}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_576I
	static struct vmode_data HDMI_576I = {
		.vout_mode = GXAV_VOUT_HDMI_576I,
		.values = {
			{0x66, 0x10},
			{0x67, 0x15},
			{0x68, 0x01},
			{0x30, 0x03},
			{0x31, 0xC0},
			{0x32, 0x06},
			{0x33, 0x20},
			{0x34, 0x01},
			{0x35, 0xd8},
			{0x36, 0x00},
			{0x37, 0x7E},
			{0x38, 0x00},
			{0x39, 0x71},
			{0x3a, 0x02},
			{0x3d, 0x18},
			{0x3e, 0x16},
			{0x3f, 0x03}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_480P
	static struct vmode_data HDMI_480P = {
		.vout_mode = GXAV_VOUT_HDMI_480P,
		.values = {
			{0x66, 0x10},
			{0x67, 0x03},
			{0x30, 0x61},
			{0x31, 0x5a},
			{0x32, 0x03},
			{0x33, 0x8a},
			{0x34, 0x00},
			{0x35, 0x5a},
			{0x36, 0x00},
			{0x37, 0x3e},
			{0x38, 0x00},
			{0x39, 0x0d},
			{0x3a, 0x02},
			{0x3d, 0x2d},
			{0x3e, 0x10},
			{0x3f, 0x06}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_576P
	static struct vmode_data HDMI_576P = {
		.vout_mode = GXAV_VOUT_HDMI_576P,
		.values = {
			{0x66, 0x10},
			{0x67, 0x12},
			{0x30, 0x01},
			{0x31, 0x60},
			{0x32, 0x03},
			{0x33, 0x90},
			{0x34, 0x00},
			{0x35, 0x65},
			{0x36, 0x00},
			{0x37, 0x40},
			{0x38, 0x00},
			{0x39, 0x71},
			{0x3a, 0x02},
			{0x3d, 0x31},
			{0x3e, 0x0c},
			{0x3f, 0x05}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_720P_50HZ
	static struct vmode_data HDMI_720P_50HZ = {
		.vout_mode = GXAV_VOUT_HDMI_720P_50HZ,
		.values = {
			{0x66, 0x10},
			{0x67, 0x13},
			{0x30, 0x0D},
			{0x31, 0xBC},
			{0x32, 0x07},
			{0x33, 0xBC},
			{0x34, 0x02},
			{0x35, 0x28},
			{0x36, 0x01},
			{0x37, 0x28},
			{0x38, 0x00},
			{0x39, 0xEE},
			{0x3a, 0x02},
			{0x3d, 0x1E},
			{0x3e, 0x19},
			{0x3f, 0x05},
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_720P_60HZ
	static struct vmode_data HDMI_720P_60HZ = {
		.vout_mode = GXAV_VOUT_HDMI_720P_60HZ,
		.values = {
			{0x66, 0x10},
			{0x67, 0x04},
			{0x30, 0x0D},
			{0x31, 0x72},
			{0x32, 0x06},
			{0x33, 0x72},
			{0x34, 0x01},
			{0x35, 0x29},
			{0x36, 0x01},
			{0x37, 0x28},
			{0x38, 0x00},
			{0x39, 0xEE},
			{0x3a, 0x02},
			{0x3d, 0x1E},
			{0x3e, 0x19},
			{0x3f, 0x05}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080I_50HZ
	static struct vmode_data HDMI_1080I_50HZ = {
		.vout_mode = GXAV_VOUT_HDMI_1080I_50HZ,
		.values = {
			{0x66, 0x10},
			{0x67, 0x14},
			{0x30, 0x0F},
			{0x31, 0x50},
			{0x32, 0x0A},
			{0x33, 0xd0},
			{0x34, 0x02},
			{0x35, 0xD3},
			{0x36, 0x00},
			{0x37, 0x2C},
			{0x38, 0x00},
			{0x39, 0x65},
			{0x3a, 0x04},
			{0x3d, 0x16},
			{0x3e, 0x14},
			{0x3f, 0x05}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080I_60HZ
	static struct vmode_data HDMI_1080I_60HZ = {
		.vout_mode = GXAV_VOUT_HDMI_1080I_60HZ,
		.values = {
			{0x66, 0x00},
			{0x67, 0x05},
			{0x30, 0x0F},
			{0x31, 0x98},
			{0x32, 0x08},
			{0x33, 0x18},
			{0x34, 0x01},
			{0x35, 0xD3},
			{0x36, 0x00},
			{0x37, 0x2C},
			{0x38, 0x00},
			{0x39, 0x65},
			{0x3a, 0x04},
			{0x3d, 0x16},
			{0x3e, 0x14},
			{0x3f, 0x05}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080P_50HZ
	static struct vmode_data HDMI_1080P_50HZ = {
		.vout_mode = GXAV_VOUT_HDMI_1080P_50HZ,
		.values = {
			{0x66, 0x00},
			{0x67, 0x10},
			{0x30, 0x0D},
			{0x31, 0x50},
			{0x32, 0x0A},
			{0x33, 0xD0},
			{0x34, 0x02},
			{0x35, 0xE1},
			{0x36, 0x00},
			{0x37, 0x2C},
			{0x38, 0x00},
			{0x39, 0x65},
			{0x3a, 0x04},
			{0x3d, 0x2D},
			{0x3e, 0x29},
			{0x3f, 0x05}
		}
	};
#endif

#ifdef ENABLE_YPBPR_HDMI_1080P_60HZ
	static struct vmode_data HDMI_1080P_60HZ = {
		.vout_mode = GXAV_VOUT_HDMI_1080P_60HZ,
		.values = {
			{0x66, 0x00},
			{0x67, 0x10},
			{0x30, 0x0D},
			{0x31, 0x98},
			{0x32, 0x08},
			{0x33, 0x18},
			{0x34, 0x01},
			{0x35, 0xE1},
			{0x36, 0x00},
			{0x37, 0x2C},
			{0x38, 0x00},
			{0x39, 0x65},
			{0x3a, 0x04},
			{0x3d, 0x2D},
			{0x3e, 0x29},
			{0x3f, 0x05}
		}
	};
#endif

	struct vmode_data *configs[] = {
#ifdef ENABLE_YPBPR_HDMI_480I
		&HDMI_480I,
#endif
#ifdef ENABLE_YPBPR_HDMI_576I
		&HDMI_576I,
#endif
#ifdef ENABLE_YPBPR_HDMI_480P
		&HDMI_480P,
#endif
#ifdef ENABLE_YPBPR_HDMI_576P
		&HDMI_576P,
#endif
#ifdef ENABLE_YPBPR_HDMI_720P_50HZ
		&HDMI_720P_50HZ,
#endif
#ifdef ENABLE_YPBPR_HDMI_720P_60HZ
		&HDMI_720P_60HZ,
#endif
#ifdef ENABLE_YPBPR_HDMI_1080I_50HZ
		&HDMI_1080I_50HZ,
#endif
#ifdef ENABLE_YPBPR_HDMI_1080I_60HZ
		&HDMI_1080I_60HZ,
#endif
#ifdef ENABLE_YPBPR_HDMI_1080P_50HZ
		&HDMI_1080P_50HZ,
#endif
#ifdef ENABLE_YPBPR_HDMI_1080P_60HZ
		&HDMI_1080P_60HZ,
#endif
		NULL
	};
	
	int id = 0;
	while(configs[id]) {
		if (configs[id]->vout_mode == vout_mode) {
			int i;

			hdmi_write(0x93, 0xf8); // close EDID interrupt mask
			hdmi_write(0x5f, 0x06); // AVI set
			hdmi_write(0x60, 0x82); // InfoFrame Type
			hdmi_write(0x61, 0x02); // Version 1
			hdmi_write(0x62, 0x0d); // Length of AVI InfoFrame
			hdmi_write(0x17, 0x22); // wanglx

			hdmi_video_set_mode(vout_mode);

			for (i = 0; i < 17; i++)
				hdmi_write(configs[id]->values[i][0], configs[id]->values[i][1]);
			break;
		}
		id++;
	}
}

void gx3201_hdmi_clock_set(GxVideoOutProperty_Mode mode)
{
	hdmi_write(0x93,0xf8);          // close EDID interrupt mask

	switch(mode){

#if (defined(ENABLE_YPBPR_HDMI_480I) || defined(ENABLE_YPBPR_HDMI_576I) || \
		defined(ENABLE_YPBPR_HDMI_480P) || defined(ENABLE_YPBPR_HDMI_576P))
		case GXAV_VOUT_HDMI_480I:
		case GXAV_VOUT_HDMI_576I:
		case GXAV_VOUT_HDMI_480P:
		case GXAV_VOUT_HDMI_576P:
			hdmi_write(0x56, 0x10);
			hdmi_write(0x57, 0x00);
			hdmi_write(0x58, 0x40);
			hdmi_write(0x59, 0xa8);
			hdmi_write(0x5a, 0x0e);
			hdmi_write(0x5b, 0x38);
			hdmi_write(0x5c, 0x0e);
			hdmi_write(0x5d, 0x31);
			hdmi_write(0x5e, 0x00);
			break;
#endif

#if (defined(ENABLE_YPBPR_HDMI_720P_50HZ) || defined(ENABLE_YPBPR_HDMI_720P_60HZ) || \
		defined(ENABLE_YPBPR_HDMI_1080I_50HZ) || defined(ENABLE_YPBPR_HDMI_1080I_60HZ))
		case GXAV_VOUT_HDMI_720P_50HZ:
		case GXAV_VOUT_HDMI_720P_60HZ:
		case GXAV_VOUT_HDMI_1080I_50HZ:
		case GXAV_VOUT_HDMI_1080I_60HZ:
			hdmi_write(0x56, 0x15);
			hdmi_write(0x57, 0x00);
			hdmi_write(0x58, 0x40);
			hdmi_write(0x59, 0xac);
			hdmi_write(0x5a, 0x0e);
			hdmi_write(0x5b, 0x3f);
			hdmi_write(0x5c, 0x0e);
			hdmi_write(0x5d, 0x31);
			hdmi_write(0x5e, 0x00);
			break;
#endif

#if (defined(ENABLE_YPBPR_HDMI_1080P_50HZ) || defined(ENABLE_YPBPR_HDMI_1080P_60HZ))
		case GXAV_VOUT_HDMI_1080P_50HZ:
		case GXAV_VOUT_HDMI_1080P_60HZ:
			hdmi_write(0x56,0x1a);
			hdmi_write(0x57,0x00);
			hdmi_write(0x58,0x40);
			hdmi_write(0x59,0xac);
			hdmi_write(0x5a,0x0e);
			hdmi_write(0x5b,0x3f);
			hdmi_write(0x5c,0x0e);
			hdmi_write(0x5d,0x31);
			hdmi_write(0x5e,0x00);
			break;
#endif

		default:
			break;
	}

	hdmi_write(0x00,0x4c);
	gx_rtc_delay_ms(2);

	hdmi_write(0x00,0x44);
	gx_rtc_delay_ms(2);

	hdmi_write(0x00,0x84);
	hdmi_write(0x45,0x00);
}

void gx3201_config_videoout_Clock(int sub_id, int mode){
	if(sub_id == 0){

		switch(mode)
		{

#if (defined(ENABLE_YPBPR_HDMI_480I) || defined(ENABLE_YPBPR_HDMI_576I))
			case GXAV_VOUT_PAL:
			case GXAV_VOUT_PAL_M:
			case GXAV_VOUT_PAL_N:
			case GXAV_VOUT_PAL_NC:
			case GXAV_VOUT_NTSC_M:
			case GXAV_VOUT_NTSC_443:
			case GXAV_VOUT_YCBCR_480I:
			case GXAV_VOUT_YCBCR_576I:
			case GXAV_VOUT_HDMI_480I:
			case GXAV_VOUT_HDMI_576I:
				Gx3201_Vpu_SetBufferStateDelay(0xc0);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	|=	(1<<30); //DIS SVPU CORRECT
				config_videoout_ClockSourceSel(4,0); //sel pll video 1.188GHz

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 42;//ratio;

				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M

				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,0);  //148.5M div config
				config_videoout_ClockDIVConfig(11,0);  //148.5M div rsts
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<26);
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;
#endif

#if (defined(ENABLE_YPBPR_HDMI_480P))
			case GXAV_VOUT_YPBPR_480P:
			case GXAV_VOUT_HDMI_480P:
			case GXAV_VOUT_VGA_480P:

				Gx3201_Vpu_SetBufferStateDelay(0x60);

				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	&=	~(1<<30); //EN SVPU CORRECT
				config_videoout_ClockSourceSel(4,0); //sel pll video 297M

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 20;//ratio;

				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M

				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,0);  //148.5M div config
				config_videoout_ClockDIVConfig(11,0);  //148.5M div rst
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst

				*(volatile unsigned int *)(0xa030a174) |= 1<<26;
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;
#endif

#if (defined(ENABLE_YPBPR_HDMI_576P))
			case GXAV_VOUT_YPBPR_576P:
			case GXAV_VOUT_HDMI_576P:
			case GXAV_VOUT_VGA_576P:
				Gx3201_Vpu_SetBufferStateDelay(0x60);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	|=	(1<<30); //DIS SVPU CORRECT

				config_videoout_ClockSourceSel(4,0); //sel pll video 297M

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 20;//ratio;

				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M

				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,0);  //148.5M div config
				config_videoout_ClockDIVConfig(11,0);  //148.5M div rst
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst 

				*(volatile unsigned int *)(0xa030a174) |= 1<<26;
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;
#endif

#if (defined(ENABLE_YPBPR_HDMI_720P_50HZ) || defined(ENABLE_YPBPR_HDMI_1080I_50HZ))
			case GXAV_VOUT_YPBPR_720P_50HZ:
			case GXAV_VOUT_YPBPR_1080I_50HZ:
			case GXAV_VOUT_HDMI_720P_50HZ:
			case GXAV_VOUT_HDMI_1080I_50HZ:
				Gx3201_Vpu_SetBufferStateDelay(0x30);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	|=	(1<<30); //DIS SVPU CORRECT

				config_videoout_ClockSourceSel(4,0); //sel pll video 297M

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 6;//ratio;
				//*(volatile unsigned int *)(0xa030a000+0x24) |= 14;//ratio;huanglei tmp 2012-10-11
				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M

				//config_videoout_ClockDIVConfig(9,0);  //148.5M div config huanglei tmp 2012-10-11
				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,0);  //148.5M div config
				config_videoout_ClockDIVConfig(11,0);  //148.5M div rst
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst

				*(volatile unsigned int *)(0xa030a174) |= 1<<26;
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;
#endif

#if (defined(ENABLE_YPBPR_HDMI_720P_60HZ) || defined(ENABLE_YPBPR_HDMI_1080I_60HZ))
			case GXAV_VOUT_YPBPR_720P_60HZ:
			case GXAV_VOUT_YPBPR_1080I_60HZ:
			case GXAV_VOUT_HDMI_720P_60HZ:
			case GXAV_VOUT_HDMI_1080I_60HZ:
				Gx3201_Vpu_SetBufferStateDelay(0x30);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	|=	(1<<30); //DIS SVPU CORRECT

				config_videoout_ClockSourceSel(4,1); //sel pll video 297M

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 6;//ratio;

				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M

				config_videoout_ClockDIVConfig(11,0);  //148.5M div rst
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst
				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,0);  //148.5M div config

				*(volatile unsigned int *)(0xa030a174) |= 1<<26;
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;	
#endif

#if (defined(ENABLE_YPBPR_HDMI_1080P_50HZ))
			case GXAV_VOUT_YPBPR_1080P_50HZ:
			case GXAV_VOUT_HDMI_1080P_50HZ:
				Gx3201_Vpu_SetBufferStateDelay(0x18);
				//VPU_SET_BUFF_STATE_DELAY(gx3201vpu_reg->rBUFF_CTRL2, 0x40);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	|=	(1<<30); //DIS SVPU CORRECT

				config_videoout_ClockSourceSel(4,0);

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 2;//ratio;

				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0


				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M


				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,1);  //148.5M div config
				config_videoout_ClockDIVConfig(11,0);  //148.5M div rst
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst

				*(volatile unsigned int *)(0xa030a174) |= (1<<26);
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;	
#endif

#if (defined(ENABLE_YPBPR_HDMI_1080P_60HZ))
			case GXAV_VOUT_YPBPR_1080P_60HZ:
			case GXAV_VOUT_HDMI_1080P_60HZ:
				Gx3201_Vpu_SetBufferStateDelay(0x18);
				//VPU_SET_BUFF_STATE_DELAY(gx3201vpu_reg->rBUFF_CTRL2, 0x40);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_mepg_clk_inhibit))	|=	(1<<30); //DIS SVPU CORRECT

				config_videoout_ClockSourceSel(4,1); //sel pll video 297M

				config_videoout_ClockDIVConfig(8,0);  //rst -> 0
				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0

				config_videoout_ClockDIVConfig(8,1);  //rst -> 1

				config_videoout_ClockDIVConfig(6,0);  //bypass -> 0
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f);
				*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 2;//ratio;

				config_videoout_ClockDIVConfig(7,1);  //load_en -> 1

				config_videoout_ClockDIVConfig(7,0);  //load_en -> 0


				config_videoout_ClockSourceSel(5,1); //sel pll video 148.5M

				config_videoout_ClockDIVConfig(9,1);  //148.5M div config
				config_videoout_ClockDIVConfig(10,1);  //148.5M div config
				config_videoout_ClockDIVConfig(11,0);  //148.5M div rst
				config_videoout_ClockDIVConfig(11,1);  //148.5M div rst

				*(volatile unsigned int *)(0xa030a174) |= (1<<26);
				//*(volatile unsigned int *)(0xa030a174) &= ~(1<<26);
				*(volatile unsigned int *)(0xa030a174) &= ~(1<<25);
				*(volatile unsigned int *)(0xa030a174) |= 1<<25;
				break;
#endif
			default:
				printf("un-supported.\n");
				return;
		}
	}else {
		config_videoout_ClockDIVConfig(20,0);  //rst -> 0
		config_videoout_ClockDIVConfig(19,0);  //load_en -> 0

		config_videoout_ClockDIVConfig(20,1);  //rst -> 1

		config_videoout_ClockDIVConfig(18,0);  //bypass -> 0
		*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) &= ~(0x3f000);
		*(volatile unsigned int *)(&(gx3201_config_reg->cfg_clk)) |= 42<<12;

		config_videoout_ClockDIVConfig(19,1);  //load_en -> 1

		config_videoout_ClockDIVConfig(19,0);  //load_en -> 0

		config_videoout_ClockSourceSel(6,1);   //sel pll video 27

		config_videoout_ClockDIVConfig(22,0);  //148.5M div rst
		config_videoout_ClockDIVConfig(21,1);  //148.5M div config
		config_videoout_ClockDIVConfig(22,1);  //148.5M div rst
	}
}

void Gx3201_enable_svpu(int mode)
{
	int top_field = 0;
	int active_line = 0;

	*(volatile unsigned int*)(0xa4900088) = 1;
	*(volatile unsigned int*)(SVPU_VOUT_BASE_ADDR) |= (1<<4);
        CFG_VPU_HOT_SET(gx3201_config_reg);
        CFG_VPU_HOT_CLR(gx3201_config_reg);

	REG_SET_BIT  (&gx3201svpu_reg->rZOOM_CTRL, 0);
	REG_SET_BIT  (&gx3201svpu_reg->rSVPU_CTRL, 1);
	REG_SET_FIELD(&gx3201svpu_reg->rSVPU_CTRL, 0x0F << 4, mode,4);
	REG_SET_BIT  (&gx3201svpu_reg->rSVPU_CTRL, 0);

	while(top_field == 0)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);

	while(top_field == 0x800)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);

	while(top_field == 0)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);
	
	while(top_field == 0x800)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);
	
	while(top_field == 0)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);
	
	while(top_field == 0x800)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);
	
	while(top_field == 0)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);
	
	while(top_field == 0x800)
		Gx3201_Vpu_GetScanInfo(&active_line, &top_field);

        CFG_VPU_HOT_SET(gx3201_config_reg);
        CFG_VPU_HOT_CLR(gx3201_config_reg);
	*(volatile unsigned int*)(SVPU_VOUT_BASE_ADDR) &= ~(1<<4);
}

void vpu_svpu_hdmi_init(void)
{
	u32 i;
	//vpu输出制式   YPBPR
	for(i=0; i < vpu_init_cnt; i ++)
	{
		*(volatile unsigned int*)(VPU_VOUT_BASE_ADDR + i * 4) = p_vpu_init[i];
	}

	//svpu输出制式	CVBS
	for(i=0; i < svpu_init_cnt; i++)
	{
		*(volatile unsigned int*)(SVPU_VOUT_BASE_ADDR + i * 4) = p_svpu_init[i];
	}

	//vpu&hdmi clk config
	gx3201_config_videoout_Clock(0, vpu_hdmi_vout_mode);

	//svpu clk config & parameters config, vpu/svpu hot reset
	gx3201_config_videoout_Clock(1, 0);
	Gx3201_enable_svpu(svpu_mode);

	//hdmi输出制式
	gx3201_config_reg->cfg_mpeg_cold_reset |= (1<<7);
	gx3201_config_reg->cfg_mpeg_cold_reset &= ~(1<<7);
	gx3201_hdmi_mode_select();
	gx3201_hdmi_audioout_set(0);
	gx3201_hdmi_videoout_set(vpu_hdmi_vout_mode);
	gx3201_hdmi_clock_set(vpu_hdmi_vout_mode);

	//video dac config
	*(volatile unsigned int *)(SVPU_BASE_ADDR + 0X84) = 0x1f;
	*(volatile unsigned int *)(SVPU_BASE_ADDR + 0x80) = 0xffffffff;
}

static void gx_allocate_bs_buffer(DecoderParameter *p_dec_par)
{
	WRITE_REG(JPEG_BS_BUF_START_ADDR,p_dec_par->bs_buffer_start_addr,32,0);
	WRITE_REG(JPEG_BS_BUF_SIZE,p_dec_par->bs_buffer_size,32,0);
	WRITE_REG(JPEG_BS_BUFFER_ALMOST_EMPTY_TH,0,32,0);
	//printf("[JPEG] BS BUFFER ADDR = 0x%x  SIZE = 0x%x\n",p_dec_par->bs_buffer_start_addr,p_dec_par->bs_buffer_size);
}

static void gx_allocate_frame_buffer(DecoderParameter *p_dec_par)
{
	WRITE_REG(JPEG_FRAME_BUFFER_Y_BASE_ADDR,  p_dec_par->frame_buffer_Y_addr  & 0xffffffff, 32,  0);
	WRITE_REG(JPEG_FRAME_BUFFER_Cb_BASE_ADDR, p_dec_par->frame_buffer_Cb_addr & 0xffffffff, 32,  0);
	WRITE_REG(JPEG_FRAME_BUFFER_Cr_BASE_ADDR, p_dec_par->frame_buffer_Cr_addr & 0xffffffff, 32,  0);
	WRITE_REG(JPEG_FRAME_BUFFER_STRIDE,       p_dec_par->frame_buffer_stride,               16,  0);
	WRITE_REG(JPEG_FRAME_BUFFER_MAX_PIC_SIZE, p_dec_par->frame_buffer_W,                    16,  0);
	WRITE_REG(JPEG_FRAME_BUFFER_MAX_PIC_SIZE, p_dec_par->frame_buffer_H,                    16, 16);
	//printf("[JPEG] Y ADDR = 0x%x  Cb = 0x%x  Cr = 0x%x\n",p_dec_par->frame_buffer_Y_addr,p_dec_par->frame_buffer_Cb_addr,p_dec_par->frame_buffer_Cr_addr);
}

static int gx_jpeg_run(void)
{
	WRITE_REG(JPEG_INT_STATUS,0xffffffff,32,0); // clear int status
	WRITE_REG(JPEG_DEC_CTRL,1,2,8);             // config jpeg zoom mode
	dcache_flush();
	WRITE_REG(JPEG_DEC_CTRL,1,1,0);             // start jpeg decode
	while(1){
		if(READ_REG(JPEG_INT_STATUS, 1, 0)){	//decode finish
			printf("show jpeg logo ...\r\n");
			return 0;
		}
		if(READ_REG(JPEG_INT_STATUS, 1, 3)){	//frame buf error
			printf("error: jpeg frame buf error, will return.\n");
			return -1;
		}
		if(READ_REG(JPEG_INT_STATUS, 1, 5)){	//bs buf error
			printf("error: jpeg bs buf error, will return.\n");
			return -1;
		}
		if(READ_REG(JPEG_INT_STATUS, 1, 6)){	//decode error
			printf("error: jpeg decode error, will return.\n");
			return -1;
		}
		if(READ_REG(JPEG_INT_STATUS, 1, 9)){
			WRITE_REG(JPEG_BS_BUFFER_WR_PTR,(p_dec_par->bs_buffer_size)&0xfffffff,32,0);
			WRITE_REG(JPEG_INT_STATUS, 1, 1, 9);
			WRITE_REG(JPEG_DEC_CTRL,1,1,6);             // config BS_BUF_DATA_END
		}
	}
}

static void gx_get_jpeg_info(DecoderParameter *p_dec_par)
{
	p_dec_par->jpeg_wb_width    = READ_REG(JPEG_PIC_WRITE_BACK_SIZE_INFO,16,0);
	p_dec_par->jpeg_wb_height   = READ_REG(JPEG_PIC_WRITE_BACK_SIZE_INFO,16,16);
	p_dec_par->jpeg_format      = READ_REG(JPEG_PIC_INFO,3,0);
	p_dec_par->jpeg_h_zoom      = READ_REG(JPEG_DEC_CTRL,2,20);
	p_dec_par->jpeg_v_zoom      = READ_REG(JPEG_DEC_CTRL,2,22);
	p_dec_par->jpeg_disp_width  = READ_REG(JPEG_PIC_DISPLAY_SIZE_INFO,16,0)&0xfffffffffc;
	p_dec_par->jpeg_disp_height = READ_REG(JPEG_PIC_DISPLAY_SIZE_INFO,16,16);
	p_dec_par->jpeg_progressive = READ_REG(JPEG_PIC_INFO,1,3);
	//printf("jpeg_disp %d x %d\n",p_dec_par->jpeg_disp_width,p_dec_par->jpeg_disp_height);

	if((p_dec_par->jpeg_disp_width && p_dec_par->jpeg_disp_height) == 0)
		printf("%s jpeg_disp_width/jpeg_disp_height == 0, decode error, please check jpeg file.\n", __func__);
}

/* change format to 444 */
static int gx_jpeg_extend_cbcr_444(u8 *src_cb,u8 *src_cr,u8 *dest_cb,u8 *dest_cr,DecoderParameter *p_dec_par)
{
	u32 i,j;
	u8  *copy_cb;
	u8  *copy_cr;
	u8	h_extend , v_extend;
	u32 max_x,max_y;

	if((p_dec_par->jpeg_format & 0x1)  || (p_dec_par->jpeg_format & 0x4))  //4:2:2 or 4:4:4 or 4:0:0
	{
		h_extend = 0;
		max_x = p_dec_par->jpeg_disp_width;
	}
	else
	{
		max_x  = (p_dec_par->jpeg_disp_width) >>1;
		h_extend = 1;
	}


	if((p_dec_par->jpeg_format & 0x2)  || (p_dec_par->jpeg_format & 0x4))  //2:2:4 or 4:4:4 or 4:0:0
	{
		max_y = p_dec_par->jpeg_disp_height;
		v_extend = 0;
	}
	else
	{
		max_y = (p_dec_par->jpeg_disp_height) >> 1;
		v_extend = 1;
	}
	//printf("cbcr_width X cbcr_height = %d X %d h_extend = %d , v_extend = %d \n",p_dec_par->jpeg_disp_width,p_dec_par->jpeg_disp_height,h_extend,v_extend);

	if(h_extend)
	{
		for(j= 0;j<max_y;j++)
		{
			copy_cb = dest_cb ;
			copy_cr = dest_cr ;
			for(i= 0;i<max_x;i++)
			{
				*dest_cr++  = *src_cr;
				*dest_cr++  = *src_cr++;

				*dest_cb++  = *src_cb;
				*dest_cb++  = *src_cb++;
			}

			if(v_extend)
			{
				for(i= 0;i<max_x*2;i++)
				{
					*dest_cr++  = *copy_cr++;
					*dest_cb++  = *copy_cb++;
				}
			}
			src_cb = src_cb + (p_dec_par->frame_buffer_stride - max_x);
			src_cr = src_cr + (p_dec_par->frame_buffer_stride - max_x);
		}
	}
	else
	{
		for(j= 0;j<max_y;j++)
		{
			copy_cb = dest_cb ;
			copy_cr = dest_cr ;
			for(i= 0;i<max_x;i++)
			{
				//4:0:0 fill 0x80 in cbcr
				if(p_dec_par->jpeg_format == 4)
				{
					//printf("[JPEG] white_and_black\n");
					*dest_cr++  = 0x80;

					*dest_cb++  = 0x80;
				}
				else
				{
					*dest_cr++  = *src_cr++;

					*dest_cb++  = *src_cb++;
				}
			}
			if(v_extend)
			{
				for(i= 0;i<max_x;i++)
				{
					*dest_cr++  = *copy_cr++;
					*dest_cb++  = *copy_cb++;
				}
			}
			src_cb = src_cb + (p_dec_par->frame_buffer_stride - max_x);
			src_cr = src_cr + (p_dec_par->frame_buffer_stride - max_x);
		}
	}
	return 0;
}

/* change 444 to UYVY */
static int gx_jpeg_UYVY(u8 *src_y,u8 *src_cb,u8 *src_cr,u8 *dest,DecoderParameter *p_dec_par)
{
	u32	i,j;
	u8 tmp;

	for(j = 0;j<p_dec_par->jpeg_disp_height;j++)
	{
		for(i= 0;i<(p_dec_par->jpeg_disp_width>>1);i++)
		{
			tmp = *src_cb++;
			*dest++ = (tmp + *src_cb++)>>1;
			*dest++ = *src_y++;
			tmp = *src_cr++;
			*dest++ = (tmp + *src_cr++)>>1;
			*dest++ = *src_y++;
		}
		src_y = src_y + (p_dec_par->frame_buffer_stride - p_dec_par->jpeg_disp_width);
	}
	return 0;
}

static int gx_jpeg_disp(int pp_frame_stride , int pp_addr , int source_height , int	jpg_mode)
{
	 if((jpg_mode == 0 )||(jpg_mode ==1))
	{
		*(volatile u32*)(VPU_BASE_ADDR + 0x68) = pp_addr ;
		*(volatile u32*)(VPU_BASE_ADDR + 0x6c) = pp_addr + pp_frame_stride;
		*(volatile u32*)(VPU_BASE_ADDR + 0x70) = pp_addr + pp_frame_stride * source_height;
		*(volatile u32*)(VPU_BASE_ADDR + 0x74) = pp_addr + pp_frame_stride * source_height + pp_frame_stride;
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) &= ~(0x1fff);
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) |= pp_frame_stride;
	}
	else
	{
		*(volatile u32*)(VPU_BASE_ADDR + 0x68) = pp_addr ;
		*(volatile u32*)(VPU_BASE_ADDR + 0x6c) = pp_addr + (pp_frame_stride << 1);
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) &= ~(0x1fff);
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) |= (pp_frame_stride << 1);
	}
	*(volatile u32*)(VPU_BASE_ADDR + 0x40) |= 1;
	*(volatile u32*)(VPU_BASE_ADDR + 0x58) &= ~(0x3<<30);
	*(volatile u32*)(VPU_BASE_ADDR + 0x58) |= jpg_mode<<30;
	return 0;
}

static int gx_jpeg_vpu_size(int source_height, int source_length, int dest_height, int dest_length, int start_x, int start_y, int pp_frame_stride, enum ypbpr_hdmi_mode_enum vout_mode)
{

	int hzoom = 4096, vzoom = 4096;
	int hdownscale = 0, vdownscale = 0;
	int start_x_here = 0, start_y_here = 0;
	int vtbais = 0, vbbais = 0;
	int i = 0;
	int vpu_mode = 1;

	source_height = (source_height/2) * 2;
	source_length = (source_length/8) * 8;
	dest_height = (dest_height/2) * 2;
	dest_length = (dest_length/8) * 8;

	switch(vout_mode)
	{
		case	G_YPBPR_HDMI_480I:
		case	G_YPBPR_HDMI_480P:
		{
			if((dest_height + start_y) > 480)
				return 1;
			if((dest_length + start_x)>720)
				return 1;
			break;
		}
		case	G_YPBPR_HDMI_576I:
		case	G_YPBPR_HDMI_576P:
		{
			if((dest_height + start_y) > 576)
				return 1;
			if((dest_length + start_x)>720)
				return 1;
			break;
		}
		case	G_YPBPR_HDMI_720P_50HZ:
		case	G_YPBPR_HDMI_720P_60HZ:
		{
			if((dest_height + start_y) > 720)
				return 1;
			if((dest_length + start_x)>1280)
				return 1;
			break;
		}
		case	G_YPBPR_HDMI_1080I_50HZ:
		case	G_YPBPR_HDMI_1080I_60HZ:
		case	G_YPBPR_HDMI_1080P_50HZ:
		case	G_YPBPR_HDMI_1080P_60HZ:
		{
			if((dest_height + start_y) > 1080)
				return 1;
			if((dest_length + start_x)>1920)
				return 1;
			break;
		}
		default:
			break;
	}
	if(source_length	!=	dest_length)
		hzoom = (source_length - 1)*4096/( dest_length - 1 ) + 1;
	if(hzoom > 4096*4)
	{
		hdownscale = 1;
		hzoom = ((source_length/2) - 1)*4096/ (dest_length - 1 ) + 1;
		if(hzoom > 4096*4)
			return 1;
	}

	if((dest_length-1) > ((source_length/(1+ hdownscale)-1)*4096/hzoom))
		start_x_here = ((dest_length-1) - ((source_length/(1+ hdownscale)-1)*4096/hzoom)) /2;

	start_y_here = 0;

	switch(vout_mode) {
		case G_YPBPR_HDMI_480I:
		case G_YPBPR_HDMI_576I:
		case G_YPBPR_HDMI_1080I_50HZ:
		case G_YPBPR_HDMI_1080I_60HZ:
			if (source_height != dest_height)
				vzoom = (source_height - 1) * 4096 / (dest_height - 1 ) + 1;

			if(vzoom >= 4096) {
				vpu_mode = 0;
				if(vzoom > 4096 * 4) {
					vdownscale = 1;
					vzoom = ((source_height / 2) - 1) * 4096 / (dest_height - 1 ) + 1;
					if(vzoom > 4096 * 4)
						return 1;
				}
			}
			else {
				vtbais = 0;
				vbbais = vzoom/2;
			}

			if((dest_height-1) > (source_height*(1+vpu_mode)/(1+ vdownscale)-1)*4096/(vzoom*(1+vpu_mode)) )
				start_y_here = ((dest_height-1) - (source_height*(1+vpu_mode)/(1+ vdownscale)-1)*4096/(vzoom*(1+vpu_mode))) /2;

			break;
		case G_YPBPR_HDMI_480P:
		case G_YPBPR_HDMI_576P:
		case G_YPBPR_HDMI_720P_50HZ:
		case G_YPBPR_HDMI_720P_60HZ:
		case G_YPBPR_HDMI_1080P_50HZ:
		case G_YPBPR_HDMI_1080P_60HZ:
			vzoom = (source_height - 1) * 4096/ (dest_height - 1 ) + 1;
			if(vzoom >= 4096) {
				if(vzoom > 4096 * 4) {
					vdownscale = 1;
					vzoom = ((source_height/2) - 1)*4096/ (dest_height - 1 ) + 1;
					if(vzoom > 4096*4)
						return 1;
				}
			}
			vtbais = 0;
			vbbais = 0;

			if((dest_height-1) > (source_height*(1+vpu_mode)/(1+ vdownscale)-1)*4096/(vzoom*(1+vpu_mode)/2))
				//start_y_here = ((dest_height-1) - (((source_height*(1+vpu_mode)/(1+ vdownscale))-1)<<12)/((vzoom*(1+vpu_mode))>>1))>>1;
				start_y_here = 0;
			break;
		default:
			break;
	}

	{
		if(vdownscale)
			*(volatile u32*)(VPU_BASE_ADDR + 0x40) |= (1<<2);
		else
			*(volatile u32*)(VPU_BASE_ADDR + 0x40) &= ~(1<<2);

		if(hdownscale)
			*(volatile u32*)(VPU_BASE_ADDR + 0x40) |= (1<<3);
		else
			*(volatile u32*)(VPU_BASE_ADDR + 0x40) &= ~(1<<3);

		*(volatile u32*)(VPU_BASE_ADDR + 0x44)  = vtbais | vbbais<<16;
		*(volatile u32*)(VPU_BASE_ADDR + 0x48)  = (start_x + start_x_here) | (start_y + start_y_here)<<16;
		*(volatile u32*)(VPU_BASE_ADDR + 0x4c)  = source_length | source_height<<16;
		*(volatile u32*)(VPU_BASE_ADDR + 0x50)  = dest_length | dest_height<<16;
		*(volatile u32*)(VPU_BASE_ADDR + 0x54)  = hzoom | vzoom<<16;
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) &= ~(0x7ff<<16);
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) |= (((source_length>>2)>>3)<<3)<<16 ;
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) &= ~(0x1<<29);
		*(volatile u32*)(VPU_BASE_ADDR + 0x58) |= vpu_mode<<29;

		// FIX ?
		for(i=0;i<64;i++)
			*(volatile u32*)( VPU_BASE_ADDR +0x0600 + i * 4) = pp_phase[i];
		for(i=0;i<64;i++)
			*(volatile u32*)( VPU_BASE_ADDR +0x0700 + i * 4) = pp_phase[i];
	}
	return 0;
}

int show_jpeg_par_init(unsigned char *jpeg_buf, unsigned int jpeg_size, enum cvbs_mode_enum cvbs_mode, enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode)
{
	int output_w = 0,output_h = 0;

	switch(ypbpr_hdmi_mode){

#ifdef ENABLE_YPBPR_HDMI_480I
		case G_YPBPR_HDMI_480I:
			svpu_mode = 8;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_480I;
			p_vpu_init = gx3201_dve_ycbcr_480i;
			vpu_init_cnt = sizeof(gx3201_dve_ycbcr_480i) / sizeof(gx3201_dve_ycbcr_480i[0]);
			output_w = 640;
			output_h = 480;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_480P
		case G_YPBPR_HDMI_480P:
			svpu_mode = 9;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_480P;
			p_vpu_init = gx3201_dve_ypbpr_480p;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_480p) / sizeof(gx3201_dve_ypbpr_480p[0]);
			output_w = 640;
			output_h = 480;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_576I
		case G_YPBPR_HDMI_576I:
			svpu_mode = 0;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_576I;
			p_vpu_init = gx3201_dve_ycbcr_576i;
			vpu_init_cnt = sizeof(gx3201_dve_ycbcr_576i) / sizeof(gx3201_dve_ycbcr_576i[0]);
			output_w = 720;
			output_h = 576;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_576P
		case G_YPBPR_HDMI_576P:
			svpu_mode = 1;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_576P;
			p_vpu_init = gx3201_dve_ypbpr_576p;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_576p) / sizeof(gx3201_dve_ypbpr_576p[0]);
			output_w = 720;
			output_h = 576;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_720P_50HZ
		case G_YPBPR_HDMI_720P_50HZ:
			svpu_mode = 2;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_720P_50HZ;
			p_vpu_init = gx3201_dve_ypbpr_720p_50hz;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_720p_50hz) / sizeof(gx3201_dve_ypbpr_720p_50hz[0]);
			output_w = 1280;
			output_h = 720;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_720P_60HZ
		case G_YPBPR_HDMI_720P_60HZ:
			svpu_mode = 10;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_720P_60HZ;
			p_vpu_init = gx3201_dve_ypbpr_720p_60hz;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_720p_60hz) / sizeof(gx3201_dve_ypbpr_720p_60hz[0]);
			output_w = 1280;
			output_h = 720;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_1080I_50HZ
		case G_YPBPR_HDMI_1080I_50HZ:
			svpu_mode = 3;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_1080I_50HZ;
			p_vpu_init = gx3201_dve_ypbpr_1080i_50hz;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_1080i_50hz) / sizeof(gx3201_dve_ypbpr_1080i_50hz[0]);
			output_w = 1920;
			output_h = 1080;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_1080I_60HZ
		case G_YPBPR_HDMI_1080I_60HZ:
			svpu_mode = 11;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_1080I_60HZ;
			p_vpu_init = gx3201_dve_ypbpr_1080i_60hz;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_1080i_60hz) / sizeof(gx3201_dve_ypbpr_1080i_60hz[0]);
			output_w = 1920;
			output_h = 1080;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_1080P_50HZ
		case G_YPBPR_HDMI_1080P_50HZ:
			svpu_mode = 4;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_1080P_50HZ;
			p_vpu_init = gx3201_dve_ypbpr_1080p_50hz;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_1080p_50hz) / sizeof(gx3201_dve_ypbpr_1080p_50hz[0]);
			output_w = 1920;
			output_h = 1080;
			break;
#endif

#ifdef ENABLE_YPBPR_HDMI_1080P_60HZ
		case G_YPBPR_HDMI_1080P_60HZ:
			svpu_mode = 12;
			vpu_hdmi_vout_mode = GXAV_VOUT_HDMI_1080P_60HZ;
			p_vpu_init = gx3201_dve_ypbpr_1080p_60hz;
			vpu_init_cnt = sizeof(gx3201_dve_ypbpr_1080p_60hz) / sizeof(gx3201_dve_ypbpr_1080p_60hz[0]);
			output_w = 1920;
			output_h = 1080;
			break;
#endif

		default:
			printf("error: ypbyr_hdmi mode not support. please modify .config to enable it. \n");
			break;
	}

	switch(cvbs_mode){

#ifdef ENABLE_PAL
		case G_PAL:
			p_svpu_init = gx3201_dve_pal_bdghi;
			svpu_init_cnt = sizeof(gx3201_dve_pal_bdghi) / sizeof(gx3201_dve_pal_bdghi[0]);
			break;
#endif

#ifdef ENABLE_PAL_M
		case G_PAL_M:
			p_svpu_init = gx3201_dve_pal_m;
			svpu_init_cnt = sizeof(gx3201_dve_pal_m) / sizeof(gx3201_dve_pal_m[0]);
			break;
#endif

#ifdef ENABLE_PAL_N
		case G_PAL_N:
			p_svpu_init = gx3201_dve_pal_n;
			svpu_init_cnt = sizeof(gx3201_dve_pal_n) / sizeof(gx3201_dve_pal_n[0]);
			break;
#endif

#ifdef ENABLE_PAL_NC
		case G_PAL_NC:
			p_svpu_init = gx3201_dve_pal_nc;
			svpu_init_cnt = sizeof(gx3201_dve_pal_nc) / sizeof(gx3201_dve_pal_nc[0]);
			break;
#endif

#ifdef ENABLE_NTSC_M
		case G_NTSC_M:
			p_svpu_init = gx3201_dve_ntsc_m;
			svpu_init_cnt = sizeof(gx3201_dve_ntsc_m) / sizeof(gx3201_dve_ntsc_m[0]);
			break;
#endif

#ifdef ENABLE_NTSC_443
		case G_NTSC_443:
			p_svpu_init = gx3201_dve_ntsc_443;
			svpu_init_cnt = sizeof(gx3201_dve_ntsc_443) / sizeof(gx3201_dve_ntsc_443[0]);
			break;
#endif
		default:
			printf("error: cvbs mode not support. please modify .config to enable it. \n");
			break;
	}

	if(((ypbpr_hdmi_mode == G_YPBPR_HDMI_720P_50HZ) ||
		(ypbpr_hdmi_mode == G_YPBPR_HDMI_1080I_50HZ) ||
		(ypbpr_hdmi_mode == G_YPBPR_HDMI_1080P_50HZ)) &&
		((cvbs_mode == G_NTSC_M)  || (cvbs_mode == G_NTSC_443))){
		printf("error: can't support 50HZ with NTSC.\n");
	}
	if(((ypbpr_hdmi_mode == G_YPBPR_HDMI_720P_60HZ) ||
		(ypbpr_hdmi_mode == G_YPBPR_HDMI_1080I_60HZ) ||
		(ypbpr_hdmi_mode == G_YPBPR_HDMI_1080P_60HZ)) &&
		((cvbs_mode == G_PAL)  || (cvbs_mode == G_PAL_M) ||
		(cvbs_mode == G_PAL_N) || (cvbs_mode == G_PAL_NC))){
		printf("error: can't support 60HZ with PAL.\n");
	}

	p_dec_par->frame_buffer_W       = output_w;
	p_dec_par->frame_buffer_H       = output_h;
	p_dec_par->frame_buffer_stride  = output_w;

	p_dec_par->bs_buffer_size       = jpeg_size;
	p_dec_par->bs_buffer_start_addr = (u32)jpeg_buf;

#define FRAME_BUF_MEMORY_SIZE 25
	extern unsigned long dram_size;
	unsigned long frame_buf_base = DRAMBASE + ((dram_size - FRAME_BUF_MEMORY_SIZE) << 20);
	unsigned long alloc_size = (p_dec_par->frame_buffer_stride * p_dec_par->frame_buffer_H + 4096) / 4096 * 4096;

	if((alloc_size * 8) > (FRAME_BUF_MEMORY_SIZE << 20)){
		printf("error: the last part of frame buf space %dM not enough for jpeg decode.\n", FRAME_BUF_MEMORY_SIZE);
		return -1;
	}

	p_dec_par->frame_buffer_Y_addr  = frame_buf_base;			//buf size: 1 * alloc_size
	p_dec_par->frame_buffer_Cb_addr = frame_buf_base + alloc_size;	//buf size: 1 * alloc_size
	p_dec_par->frame_buffer_Cr_addr = frame_buf_base + 2 * alloc_size;	//buf size: 1 * alloc_size
	p_dec_par->extend_444_Cb_addr   = frame_buf_base + 3 * alloc_size;	//buf size: 1 * alloc_size
	p_dec_par->extend_444_Cr_addr   = frame_buf_base + 4 * alloc_size;	//buf size: 1 * alloc_size
	p_dec_par->VPU_disp_UYVY_addr   = frame_buf_base + 5 * alloc_size;	//buf size: 3 * alloc_size
	//p_dec_par->jpeg_bs_buffer_wrptr	= 0x0;

	return 0;
}

void gx3201_show_jpeg(unsigned char *jpeg_buf, unsigned int jpeg_size, enum cvbs_mode_enum cvbs_mode, enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode)
{
	show_jpeg_par_init(jpeg_buf, jpeg_size, cvbs_mode, ypbpr_hdmi_mode);

	vpu_svpu_hdmi_init();

	gx_allocate_bs_buffer(p_dec_par);
	gx_allocate_frame_buffer(p_dec_par);

	if(gx_jpeg_run() == 0){
		gx_get_jpeg_info(p_dec_par);
		gx_jpeg_extend_cbcr_444((void *)p_dec_par->frame_buffer_Cb_addr,(void *)p_dec_par->frame_buffer_Cr_addr,(void *)p_dec_par->extend_444_Cb_addr,(void*)p_dec_par->extend_444_Cr_addr,p_dec_par);
		gx_jpeg_UYVY((void *)p_dec_par->frame_buffer_Y_addr,(void *)p_dec_par->extend_444_Cb_addr,(void *)p_dec_par->extend_444_Cr_addr,(void *)p_dec_par->VPU_disp_UYVY_addr,p_dec_par);
		gx_jpeg_vpu_size( p_dec_par->jpeg_disp_height,p_dec_par->jpeg_disp_width,p_dec_par->frame_buffer_H,p_dec_par->frame_buffer_W,0,0,p_dec_par->jpeg_disp_width,ypbpr_hdmi_mode);
		gx_jpeg_disp(p_dec_par->jpeg_disp_width,p_dec_par->VPU_disp_UYVY_addr,p_dec_par->jpeg_disp_height,2);
	}
}

void platform_show_logo(unsigned char *logo_buf, unsigned int logo_size, enum cvbs_mode_enum cvbs_mode, enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode)
{
	gx3201_show_jpeg(logo_buf, logo_size, cvbs_mode, ypbpr_hdmi_mode);
}


/* ---------------------------------------------------------------------------
 * gx6605s board: show a JPEG on the VPU picture (PIC) layer WITHOUT touching
 * the video output. gx3201_show_jpeg() runs vpu_svpu_hdmi_init(), which
 * rewrites the DVE tables and stops the 1080p60 raster that
 * gx_vpu_1080p60_init() brought up (HW-verified). Everything else here is the
 * vendor sequence from gx3201_show_jpeg(), with three deliberate differences:
 *  - show_jpeg_par_init() is not called. Of what it sets, only the frame-buffer
 *    size and bitstream fields matter here (its DVE-table choice only feeds
 *    vpu_svpu_hdmi_init), and calling it would link in every DVE mode table,
 *    pushing stage2 past the 0x24000 stage-1 copy size.
 *  - the frame buffers go where the vendor formula puts them on a 64 MB board,
 *    DRAMBASE + (64 - 25) MB = 0x92700000 (well below the loader at
 *    0x93F60000). The vendor formula uses dram_size, which this loader never
 *    sets (only ate/gxate.c does).
 *  - the decode wait is bounded, so a stuck decoder cannot hang the boot.
 * ------------------------------------------------------------------------- */
extern void udelay(unsigned int usec);
extern void dcache_flush(void);

#define LOGO_FB_BASE		(DRAMBASE + ((64 - 25) << 20))
#define LOGO_DECODE_TIMEOUT_US	2000000

static int gx_jpeg_run_bounded(void)
{
	unsigned int waited;

	WRITE_REG(JPEG_INT_STATUS, 0xffffffff, 32, 0);	/* clear int status */
	WRITE_REG(JPEG_DEC_CTRL, 1, 2, 8);		/* zoom mode, as vendor */
	dcache_flush();					/* bitstream -> DRAM */
	WRITE_REG(JPEG_DEC_CTRL, 1, 1, 0);		/* start decode */
	for (waited = 0; waited < LOGO_DECODE_TIMEOUT_US; waited += 10) {
		if (READ_REG(JPEG_INT_STATUS, 1, 0))
			return 0;			/* decode finished */
		if (READ_REG(JPEG_INT_STATUS, 1, 3) || READ_REG(JPEG_INT_STATUS, 1, 5) ||
		    READ_REG(JPEG_INT_STATUS, 1, 6)) {
			printf("logo: jpeg decoder error, status 0x%x\n", READ_REG(JPEG_INT_STATUS, 32, 0));
			return -1;
		}
		if (READ_REG(JPEG_INT_STATUS, 1, 9)) {	/* decoder asks for the bitstream end */
			WRITE_REG(JPEG_BS_BUFFER_WR_PTR, (p_dec_par->bs_buffer_size) & 0xfffffff, 32, 0);
			WRITE_REG(JPEG_INT_STATUS, 1, 1, 9);
			WRITE_REG(JPEG_DEC_CTRL, 1, 1, 6);	/* BS_BUF_DATA_END */
		}
		udelay(10);
	}
	printf("logo: jpeg decode timed out, status 0x%x\n", READ_REG(JPEG_INT_STATUS, 32, 0));
	return -1;
}

int gx3201_show_jpeg_keep_vout(unsigned char *jpeg_buf, unsigned int jpeg_size,
			       enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode)
{
	unsigned long alloc;

	switch (ypbpr_hdmi_mode) {	/* output size, as show_jpeg_par_init() */
	case G_YPBPR_HDMI_1080I_50HZ:
	case G_YPBPR_HDMI_1080I_60HZ:
	case G_YPBPR_HDMI_1080P_50HZ:
	case G_YPBPR_HDMI_1080P_60HZ:
		p_dec_par->frame_buffer_W = 1920;
		p_dec_par->frame_buffer_H = 1080;
		break;
	case G_YPBPR_HDMI_720P_50HZ:
	case G_YPBPR_HDMI_720P_60HZ:
		p_dec_par->frame_buffer_W = 1280;
		p_dec_par->frame_buffer_H = 720;
		break;
	default:
		printf("logo: unsupported output mode %d\n", ypbpr_hdmi_mode);
		return -1;
	}
	p_dec_par->frame_buffer_stride  = p_dec_par->frame_buffer_W;
	p_dec_par->bs_buffer_size       = jpeg_size;
	p_dec_par->bs_buffer_start_addr = (u32)jpeg_buf;

	alloc =(p_dec_par->frame_buffer_stride * p_dec_par->frame_buffer_H + 4096) / 4096 * 4096;
	p_dec_par->frame_buffer_Y_addr  = LOGO_FB_BASE;
	p_dec_par->frame_buffer_Cb_addr = LOGO_FB_BASE + 1 * alloc;
	p_dec_par->frame_buffer_Cr_addr = LOGO_FB_BASE + 2 * alloc;
	p_dec_par->extend_444_Cb_addr   = LOGO_FB_BASE + 3 * alloc;
	p_dec_par->extend_444_Cr_addr   = LOGO_FB_BASE + 4 * alloc;
	p_dec_par->VPU_disp_UYVY_addr   = LOGO_FB_BASE + 5 * alloc;	/* 3 * alloc long */

	gx_allocate_bs_buffer(p_dec_par);
	gx_allocate_frame_buffer(p_dec_par);
	if (gx_jpeg_run_bounded() != 0)
		return -1;

	gx_get_jpeg_info(p_dec_par);
	if (p_dec_par->jpeg_disp_width == 0 || p_dec_par->jpeg_disp_height == 0)
		return -1;
	printf("logo: decoded %dx%d\n", p_dec_par->jpeg_disp_width, p_dec_par->jpeg_disp_height);

	dcache_flush();		/* drop stale lines before the CPU reads the decoder output */
	gx_jpeg_extend_cbcr_444((void *)p_dec_par->frame_buffer_Cb_addr, (void *)p_dec_par->frame_buffer_Cr_addr,
				(void *)p_dec_par->extend_444_Cb_addr, (void *)p_dec_par->extend_444_Cr_addr, p_dec_par);
	gx_jpeg_UYVY((void *)p_dec_par->frame_buffer_Y_addr, (void *)p_dec_par->extend_444_Cb_addr,
		     (void *)p_dec_par->extend_444_Cr_addr, (void *)p_dec_par->VPU_disp_UYVY_addr, p_dec_par);
	dcache_flush();		/* UYVY frame -> DRAM before the VPU fetches it */

	if (gx_jpeg_vpu_size(p_dec_par->jpeg_disp_height, p_dec_par->jpeg_disp_width,
			     p_dec_par->frame_buffer_H, p_dec_par->frame_buffer_W,
			     0, 0, p_dec_par->jpeg_disp_width, ypbpr_hdmi_mode) != 0) {
		printf("logo: picture-layer scaling rejected\n");
		return -1;
	}
	gx_jpeg_disp(p_dec_par->jpeg_disp_width, p_dec_par->VPU_disp_UYVY_addr,
		     p_dec_par->jpeg_disp_height, 2);
	return 0;
}
