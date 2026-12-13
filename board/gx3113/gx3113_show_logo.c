#include "stdio.h"
#include "string.h"

#include "io.h"
#include "util.h"
#include "config.h"
#include "partition.h"
#include "gxhwlib_registers.h"
#include "flash.h"
#include "gx3113_show_logo_reg.h"
#include "gx_api.h"

#define ESV_CHANNEL_ID	(4)

#define VIDEO_3_FRAME_MODE      0
#define VIDEO_4_FRAME_MODE      1

#define VIDEO_FRAME_MODE	(VIDEO_4_FRAME_MODE)

#define DISP_BUF_ADDR_MASK	(0x3FFFFFF)

//MPEG2
#define MPEG2_FIELD_SIZE        (304*1024) //MPEG2 场大小
#define MPEG2_FRAME_SIZE        (MPEG2_FIELD_SIZE * 2) //MPEG2 帧大小
#define MPEG2_ESV_SIZE          (360*1024) //MPEG2 ESV大小

#ifndef NULL
#define NULL 0
#endif

#define PAGE_MAX   (128)

#define PAGE_SHIFT (12)

typedef struct gxav_rect {
	unsigned int    x;
	unsigned int    y;
	unsigned int    width;
	unsigned int    height;
} GxAvRect;

typedef struct{
	unsigned char VideoOutputInterface;
	unsigned char VideoOutputMode;
	unsigned char VideoOutputDacMode;
	unsigned char GPIOBit[2];
}VideoOutputInit;

enum{
	VIDEO_OUTPUT_RCA                       = (1 << 0) ,
	VIDEO_OUTPUT_YUV                       = (1 << 1) ,
	VIDEO_OUTPUT_SCART_RGB                 = (1 << 2) ,
	VIDEO_OUTPUT_SCART_CVBS                = (1 << 3) ,
	VIDEO_OUTPUT_CVBS_CVBS                 = (1 << 4) ,
	VIDEO_OUTPUT_SVIDEO_CVBS               = (1 << 5) ,
	VIDEO_OUTPUT_MAX		       = (1 << 6)
};//VideoOutputInterface

enum {
	VIDEO_OUTPUT_PAL                       = 1 ,  //composite PAL-BDGHI ----PAL
	VIDEO_OUTPUT_PAL_M                     = 2 ,  //composite PAL-M
	VIDEO_OUTPUT_PAL_N                     = 3 ,  //composite PAL-N
	VIDEO_OUTPUT_PAL_NC                    = 4 ,  //composite PAL-Nc
	VIDEO_OUTPUT_NTSC_M                    = 5 ,  //composite NTSC-M  ---NTSC
	VIDEO_OUTPUT_NTSC_443                  = 6 ,  //composite NTSC-4.43

	VIDEO_OUTPUT_YCBCR_480I                = 7 ,  //component interlaced 525-line system (YCbCr/RGB)
	VIDEO_OUTPUT_YCBCR_576I                = 8 ,  //component interlaced 625-line system (YCbCr/RGB)

	VIDEO_OUTPUT_YCBCR_1080I_50HZ          = 9 ,
	VIDEO_OUTPUT_YCBCR_1080I_60HZ          = 10 ,

	VIDEO_OUTPUT_YPBPR_480P                = 11 , //component progressive 525-line system (YPbPr)
	VIDEO_OUTPUT_YPBPR_576P                = 12 , //component progressive 625-line system (YPbPr)

	VIDEO_OUTPUT_YPBPR_720P_50HZ           = 13 ,
	VIDEO_OUTPUT_YPBPR_720P_60HZ           = 14 ,
	VIDEO_OUTPUT_YPBPR_1080P_50HZ          = 15 ,
	VIDEO_OUTPUT_YPBPR_1080P_60HZ          = 16 ,

	VIDEO_OUTPUT_VGA_480P                  = 17 , //component progressive 525-line system (VGA)
	VIDEO_OUTPUT_VGA_576P                  = 18 , //component progressive 625-line system (VGA)

	VIDEO_OUTPUT_DIGITAL_RGB_720x480_0_255 = 19 ,
	VIDEO_OUTPUT_DIGITAL_RGB_320x240_0_255 = 20 ,
	VIDEO_OUTPUT_DIGITAL_RGB_16_235        = 21 ,

	VIDEO_OUTPUT_BT656_YC_8BITS            = 22 ,
	VIDEO_OUTPUT_BT656_YC_10BITS           = 23 ,
	VIDEO_OUTPUT_MODE_MAX                  = 24
};//VideoOutputMode

static unsigned int sout_width = 720;
static unsigned int sout_height = 576;

static unsigned int gx3110_dve_pal_bdghi[] = {
	0x00010000, 0x00000000, 0x0097D47E, 0x000D7677,
	/*0x00781E13*/0x00781e0f, /*0x00B0A610*/0x0130a610, /*0x25D05940*/0x26f05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	/*0x00054137*/0x6B954141, /*0x00854137*/0x00004137, 0x00000000, 0x00000094,
	0x00000000, 0x00000000, 0x000000d2, 0x00000000,
	0x00004024, 0x001604B0, 0x0081FAE0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000002, 0x10002000, 0x40006001,
	0xA001B081, /*0xD000F000*/0xd083f000, 0x4C2D7C00, 0x0000B136,
	0x0162C6BF, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_pal_m[] = {
	0x00000001, 0x00000000, 0x009DE17E, 0x000C1661,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x6B953C47, 0x00004737, 0x00000000, 0x00000089,
	0x00000000, 0x00000000, 0x000000C2, 0x00000000,
	0x00004024, 0x001604B0, 0x0081EAD8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x3F4D6400, 0x0000B136,
	0x0162C6BF, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_pal_n[] = {
	0x00000002, 0x00000000, 0x0097D47E, 0x000D1671,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x6B953C47, 0x00003F37, 0x00000000, 0x00000082,
	0x00000000, 0x00000000, 0x000000b8, 0x00000000,
	0x00004024, 0x001604B0, 0x0081FAE0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x4C2D7C00, 0x0000B136,
	0x0162C6BF, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_pal_nc[] = {
	0x00000003, 0x00000000, 0x0097D47E, 0x000D1671,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x6B953F3F, 0x00003F37, 0x00000000, 0x00000089,
	0x00000000, 0x00000000, 0x000000c2, 0x00000000,
	0x00004024, 0x001604B0, 0x0081FAE0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x4C2D7C00, 0x0000B136,
	0x0162C6BF, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ntsc_m[] = {
	0x00010004, 0x00000000, 0x0090D47E, 0x000bb65b,
	0x20183603, 0x01C05A2C, 0x24C0F93A, 0x1BE39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x64803C47, 0x00004772, 0x00000000, 0x00000082,
	0x00000000, 0x00000000, 0x000000b8, 0x00000000,
	0x00004024, 0x001604B0, 0x0081EAD8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x3F4D6400, 0x0000B136,
	0x0162C6B3, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ntsc_443[] = {
	0x00000005, 0x00000000, 0x0090D47E, 0x000bb65b,
	0x20183603, 0x01C05A2C, 0x24C0F93A, 0x1BE39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x64803C47, 0x00004772, 0x00000000, 0x00000082,
	0x00000000, 0x00000000, 0x000000b8, 0x00000000,
	0x00004024, 0x001604B0, 0x0081EAD8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x3F4D6400, 0x0000B136,
	0x0162C6B3, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ycbcr_480i[] = {
	0x00010004, 0x00000000, 0x0090D47E, 0x000bb65b,//0x000D8678,
	0x20183603, 0x01C05A2C, 0x24C0F93A, 0x1BE39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x64803C47, 0x00004772, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00004024, 0x001604B0, 0x0081EAD8, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x3F4D6400, 0x0000B136,
	0x0162C6B3, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ycbcr_576i[] = {
	0x00010000, 0x00000000, 0x0097D47E, 0x000D1671,//0x000F166E,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x00003F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00004024, 0x001604B0, 0x0081FAE0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x4C2D7C00, 0x0000B136,
	0x0162C6BF, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ycbcr_1080i_50hz[] = {
	0x00050026, 0x00000000, 0x0097D47E, 0x000C0840,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002B22, 0x001604B0, 0x0081FC1F, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0000FFFF, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x8B549C00, 0x0000B136,
	0x02C58A4F, 0x00002271, 0x00000020, 0x00025625,
	0x00004AC4, 0x00009A2E, 0x00123461, 0x00119463,
	0x000A7A6F, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000,
};

static unsigned int gx3110_dve_ycbcr_1080i_60hz[] = {
	0x00050026, 0x00000000, 0x0097D47E, 0x000C0840,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002B22, 0x001604B0, 0x0081FC1F, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0000FFFF, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x8B512C00, 0x0000B136,
	0x02C58897, 0x00002271, 0x00000020, 0x00025625,
	0x00004AC4, 0x00009A2E, 0x00123461, 0x00119463,
	0x000A7A6F, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ypbpr_480p[] = {
	0x00030008, 0x00000000, 0x0000003F, 0x000D8678,
	0x20183603, 0x01C05A2C, 0x24C0F93A, 0x1BE39102,
	0x20885218, 0x2010F094, 0x0004B800, 0x00000000,
	0x64803C47, 0x00004772, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00004024, 0x001604B0, 0x0081FB1B, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x3F4D6400, 0x0000B136,
	0x0162C6B3, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00001135, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ypbpr_576p[] = {
	0x00030029, 0x00000000, 0x0000003F, 0x000eb68b,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x00003F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00004024, 0x001604B0, 0x0081FAE0, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x04000000, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x4C2D7C00, 0x0000B136,
	0x0162C6BF, 0x00002271, 0x0000002C, 0x00025625,
	0x00004AC4, 0x00014267, 0x00000000, 0x00000000,
	0x000A7A6F, 0x00000001, 0x10002000, 0x40006082,
	0xA000B082, 0xD081F000, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ypbpr_720p_50hz[] = {
	0x0005002D, 0x00000000, 0x0097D47E, 0x0011C61C,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002B22, 0x0012C4B0, 0x0081FB16, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0000FFFF, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x5D0F7400, 0x0000B136,
	0x014287BB, 0x00002271, 0x00000020, 0x00025625,
	0x00004AC4, 0x0000C2E7, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ypbpr_720p_60hz[] = {
	0x0005002D, 0x00000000, 0x0097D47E, 0x0011C61C,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002B22, 0x0012C4B0, 0x0081FB16, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0000FFFF, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x5D0CE000, 0x0000B136,
	0x01428671, 0x00002271, 0x00000020, 0x00025625,
	0x00004AC4, 0x0000C2E7, 0x000A726E, 0x0009BA70,
	0x000A7A6F, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ypbpr_1080p_50hz[] = {
	0x0005000E, 0x00000000, 0x0097D47E, 0x000C0840,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002B22, 0x001604B0, 0x0081FC1F, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0000FFFF, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x8BF49C00, 0x0000B136,
	0x0162CA4F, 0x00002271, 0x00000020, 0x00025625,
	0x00004AC4, 0x0001445F, 0x00123461, 0x00119463,
	0x000A7A6F, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000
};

static unsigned int gx3110_dve_ypbpr_1080p_60hz[] = {
	0x0005000E, 0x00000000, 0x0097D47E, 0x000C0840,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050800, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002B22, 0x001604B0, 0x0081FC1F, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0000FFFF, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x8BF12C00, 0x0000B136,
	0x0162C897, 0x00002271, 0x00000020, 0x00025625,
	0x00004AC4, 0x0001445F, 0x00123461, 0x00119463,
	0x000A7A6F, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000
};



/* Private variables ------------------------------------------------------ */
static volatile struct config_regs *config_reg = (struct config_regs *)CONFIG_BASE_ADDR;
static volatile struct videodec_regs *videodec_0_reg = (struct videodec_regs *)VIDEO_DEC_0_BASE_ADDR;
static volatile struct videodisp_regs *videodisp_0_reg = (struct videodisp_regs *)VIDEO_DISP_0_BASE_ADDR;
static volatile struct videodisp_ctrl_regs *videodisp_ctrl_reg = (struct videodisp_ctrl_regs *)VIDEO_DISP_CTRL_BASE_ADDR;
static volatile struct vpu_reg	*gx3110vpu_reg = (struct vpu_reg *)REG_BASE_VPU;

/* Private macros --------------------------------------------------------- */
static char fr_change_mode = 0;

static char logo_inquire = 0;
static char logo_active  = 0;

static unsigned int frame;
extern unsigned long dram0_size;


#if 0
#define gx3110_encoding_mode_config(data) \
{ \
	unsigned int reg_address = TV_BASE_ADDR; \
	unsigned int i = 0,j = 0;\
	for (i = 0,j = 0; i <= 0xdc; i += 4,j++) \
	*(volatile unsigned int *)(reg_address + i) = data[j];\
}
#else
static void  gx3110_encoding_mode_config(unsigned int *data)
{
	unsigned int reg_address = TV_BASE_ADDR;
	unsigned int i = 0,j = 0;
	for (i = 0,j = 0; i <= 0xdc; i += 4,j++)
		*(volatile unsigned int *)(reg_address + i) = data[j];
}
#endif
static int gx3110_videoout_pal_config(char encoding_mode)
{
	switch(encoding_mode)
	{
		case VIDEO_OUTPUT_PAL:
			gx3110_encoding_mode_config(gx3110_dve_pal_bdghi);
			break;
		case VIDEO_OUTPUT_PAL_M:
			gx3110_encoding_mode_config(gx3110_dve_pal_m);
			break;
		case VIDEO_OUTPUT_PAL_N:
			gx3110_encoding_mode_config(gx3110_dve_pal_n);
			break;
		case VIDEO_OUTPUT_PAL_NC:
			gx3110_encoding_mode_config(gx3110_dve_pal_nc);
			break;
		default:
			return -1;
	}
	sout_height = 576;
	sout_width = 720;
	return 0;
}

static int gx3110_videoout_ntsc_config(char encoding_mode)
{
	switch(encoding_mode)
	{
		case VIDEO_OUTPUT_NTSC_M:
			gx3110_encoding_mode_config(gx3110_dve_ntsc_m);
			break;
		case VIDEO_OUTPUT_NTSC_443:
			gx3110_encoding_mode_config(gx3110_dve_ntsc_443);
			break;
		default:
			return -1;
	}
	sout_height = 480;
	sout_width = 720;
	return 0;
}

static int gx3110_videoout_ycbcr_config(char encoding_mode)
{
	switch(encoding_mode)
	{
		case VIDEO_OUTPUT_YCBCR_480I:
			sout_height = 480;
			sout_width = 720;
			gx3110_encoding_mode_config(gx3110_dve_ycbcr_480i);
			break;
		case VIDEO_OUTPUT_YCBCR_576I:
			sout_height = 576;
			sout_width = 720;
			gx3110_encoding_mode_config(gx3110_dve_ycbcr_576i);
			break;
		case VIDEO_OUTPUT_YCBCR_1080I_50HZ:
			sout_height = 1080;
			sout_width = 1920;
			gx3110_encoding_mode_config(gx3110_dve_ycbcr_1080i_50hz);
			break;
		case VIDEO_OUTPUT_YCBCR_1080I_60HZ:
			sout_height = 1080;
			sout_width = 1920;
			gx3110_encoding_mode_config(gx3110_dve_ycbcr_1080i_60hz);
			break;
		default:
			printf("%s(),unsupport dve in pal\n",__func__);
			return -1;
	}

	return 0;
}

static int gx3110_videoout_ypbpr_config(char encoding_mode)
{
	switch(encoding_mode)
	{
		case VIDEO_OUTPUT_YPBPR_480P:
			sout_height = 480;
			sout_width = 720;
			gx3110_encoding_mode_config(gx3110_dve_ypbpr_480p);
			break;
		case VIDEO_OUTPUT_YPBPR_576P:
			sout_height = 576;
			sout_width = 720;
			gx3110_encoding_mode_config(gx3110_dve_ypbpr_576p);
			break;
		case VIDEO_OUTPUT_YPBPR_720P_50HZ:
			sout_height = 720;
			sout_width = 1080;
			gx3110_encoding_mode_config(gx3110_dve_ypbpr_720p_50hz);
			break;
		case VIDEO_OUTPUT_YPBPR_720P_60HZ:
			sout_height = 720;
			sout_width = 1080;
			gx3110_encoding_mode_config(gx3110_dve_ypbpr_720p_60hz);
			break;
		case VIDEO_OUTPUT_YPBPR_1080P_50HZ:
			sout_height = 1080;
			sout_width = 1920;
			gx3110_encoding_mode_config(gx3110_dve_ypbpr_1080p_50hz);
			break;
		case VIDEO_OUTPUT_YPBPR_1080P_60HZ:
			sout_height = 1080;
			sout_width = 1920;
			gx3110_encoding_mode_config(gx3110_dve_ypbpr_1080p_60hz);
			break;
		default:
			printf("%s(),unsupport dve in pal\n",__func__);
			return -1;
	}

	return 0;
}



static void slow_logo_inquire(void)
{
#define HIDE_PP(Regs)		Regs = (Regs & 0xFFFFFF01)
#define WAIT_PP_HIDE(Regs) 	while((Regs & 0xFE) != 0)
	if(logo_active){
		logo_active = 0;
	} else {
		logo_inquire = 1;
		HIDE_PP(*(volatile unsigned int *)(REG_BASE_VPU + 0x1c));//MIX_CTRL
		WAIT_PP_HIDE(*(volatile unsigned int *)(REG_BASE_VPU + 0x1c));
	}
}

static void show_logo_active(void)
{
#define SHOW_PP(Regs,PP_ALPHA)      (Regs = ((Regs & 0xFFFFFF01))|((((unsigned int)PP_ALPHA) & 0x7F) << 1))
#define WAIT_PP_SHOW(Regs,PP_ALPHA) while (((Regs & 0xFE) >> 1) != ((unsigned int)PP_ALPHA))

	if(logo_inquire) {
		*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x200) = 0xa0;
		*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x200) = 0xa0;
		*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x208) = 0x01;
#if 0
		*(volatile unsigned int *)(REG_BASE_VPU + PP_CTRL) |= 1;
#else
		/*
		 *modify logo by liufei
		 */
		*(volatile unsigned int *)(REG_BASE_VPU + PP_LPIC) = 0x2;
		*(volatile unsigned int *)(REG_BASE_VPU + PP_CTRL) |= 0x80000001;
#endif
		mdelay(100);

		SHOW_PP(*(volatile unsigned int *)(REG_BASE_VPU + 0x1c),0x7f);
		WAIT_PP_SHOW(*(volatile unsigned int *)(REG_BASE_VPU + 0x1c),0x7f);
		logo_inquire = 0;
	}
	else
		logo_active = 1;
}

static void set_frame_buf(unsigned int frame_no,
		unsigned int top_field_addr, unsigned int bottom_field_addr)
{
	volatile unsigned int top_start_addr;
	volatile unsigned int bottom_start_addr;

	top_start_addr = (top_field_addr & DISP_BUF_ADDR_MASK) >> 10;
	bottom_start_addr = (bottom_field_addr & DISP_BUF_ADDR_MASK) >> 10;
	switch (frame_no) {
		case 0:
			DISP_SET_FRAME0_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME0_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 1:
			DISP_SET_FRAME1_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME1_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 2:
			DISP_SET_FRAME2_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME2_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 3:
			DISP_SET_FRAME3_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME3_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 4:
			DISP_SET_FRAME4_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME4_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 5:
			DISP_SET_FRAME5_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME5_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 6:
			DISP_SET_FRAME6_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME6_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		case 7:
			DISP_SET_FRAME7_TSADDR(videodisp_0_reg, top_start_addr);
			DISP_SET_FRAME7_BSADDR(videodisp_0_reg, bottom_start_addr);
			break;

		default:
			break;
	}
}

static void assign_frame_buf(void)
{
	unsigned int top_start_addr, top_end_addr;
	unsigned int bottom_start_addr, bottom_end_addr;

	//frame = FRAME_ADDR;
	frame = DRAMBASE + ((CONFIG_DDRSIZE - 0x1) << 20);

	top_start_addr = (unsigned int)frame;
	top_end_addr = top_start_addr + MPEG2_FIELD_SIZE - 1;
	bottom_start_addr = top_end_addr + 1;
	bottom_end_addr = bottom_start_addr + MPEG2_FIELD_SIZE - 1;

	set_frame_buf(0, top_start_addr, bottom_start_addr);
	set_frame_buf(1, top_start_addr, bottom_start_addr);
	set_frame_buf(3, top_start_addr, bottom_start_addr);
	set_frame_buf(2, top_start_addr, bottom_start_addr);

}


static void display_isr(void)
{
	//-----------temp signal----------------
	unsigned int prog_seq = 0;
	unsigned int prog_frame = 0;
	unsigned int tff = 0;
	unsigned int rff = 0;
	unsigned int code_type = 0;
	unsigned int pic_str = 0;
	unsigned int first_frame = 0;
	unsigned int movie_mode;

	unsigned int tff_cur = 0;
	unsigned int rff_cur = 0;
	unsigned int prog_seq_cur = 0;
	unsigned int prog_frame_cur = 0;
	unsigned int wb_frame_cur = 0;
	unsigned int pic_str_cur = 0;
	unsigned int last_tff = 0;
	unsigned int last_rff = 0;
	unsigned int last_prog_seq = 0;
	unsigned int last_prog_frame = 0;
	unsigned int last_wb_frame_num = 0;
	unsigned int last_pic_str = 0;

	unsigned int top_field_num = 0;
	unsigned int btm_field_num = 0;
	unsigned int disp_order = 0;

	static unsigned int skip_ip_flag;
	static unsigned int last_skip_ip_flag;
	static unsigned int skip_ip_status;

	static int video_type_ip;
	static int last_video_type;
	static int v_type;
	static int wb_fra;
	static unsigned int frame_odd;
	static unsigned int field_flag;
	static unsigned int wb_frame_num_ip;
	static unsigned int wb_frame_num;
	static unsigned int forward_frame;
	static unsigned int backward_frame;

	static unsigned int wr_field_num;
	static unsigned int frame_num;

	static unsigned int prog_seq_ip;
	static unsigned int prog_frame_ip;
	static unsigned int tff_ip;
	static unsigned int rff_ip;
	static unsigned int pic_str_ip;

	static unsigned int open_flag;

	static unsigned int lit_pic_num;

	static unsigned int TOP_FIELD = 1;
	static unsigned int BTM_FIELD = 2;

	static unsigned int F24_N = 1;
	static unsigned int F25_N = 2;
	static unsigned int F2997_P = 3;
	static unsigned int F30_P = 4;

	static int wb_flag = 0;
	static char disp_fifo[256];
	static char disp_fifo_type[256];
	static char wb_fifo_type[4];
	static unsigned char disp_fifo_ptr = 0;
	static unsigned char wb_fifo_ptr = 0;
	int ip_num;
	static int skip_wb_frame_num = 4;

	unsigned int temp;

	videodec_0_reg->video_int = 0x20;

	temp = videodisp_0_reg->disp_status;
	first_frame = (temp & 0x80000) >> 19;
	skip_ip_flag = (temp & 0x100000) >> 20;

	temp = videodec_0_reg->decode_format;
	prog_seq = (temp & 0x40000) >> 18;

	temp = videodec_0_reg->video_pic_head0;
	prog_frame = (temp & 0x1);
	rff = (temp & 0x4) >> 2;
	tff = (temp & 0x100) >> 8;
	pic_str = (temp & 0x600) >> 9;
	code_type = (temp & 0xe0000000) >> 29;

	temp = videodec_0_reg->decode_format;
	movie_mode = (temp & 0x10000000) >> 28;

#ifdef PRINTF_T_R
	if (code_type == 3)	//B֡
	{
		GXUART_Printf(UartHandle, "B");
	} else if (code_type == 1) {
		GXUART_Printf(UartHandle, "I");
	} else
		GXUART_Printf(UartHandle, "P");
#endif

#ifdef    PRINTF_T_R
	//repeat_for_vpts
	temp = ((*(volatile unsigned int *)(0x3000806c)) & 0xE00000) >> 21;
	if (temp != 0)
#endif


		if (code_type == 3)	//B֡
		{		//wb_frame_num = 2;
			if (wb_flag < 4)	//ǰ4֡??˳??????,??????֡??????˳????, ????B֡???ܸ?????????��??I/P֡
			{
				wb_frame_num = wb_flag;
				wb_flag++;
			} else {
				ip_num =
					(wb_fifo_type[0] != 3) + (wb_fifo_type[1] != 3) + (wb_fifo_type[2] !=
							3) + (wb_fifo_type[3] != 3);
				if ((disp_fifo_type[wb_fifo_ptr] != 3) && (ip_num < 3)) {
					skip_wb_frame_num = disp_fifo[wb_fifo_ptr];
					wb_fifo_ptr++;
					wb_frame_num = disp_fifo[wb_fifo_ptr];
					wb_fifo_ptr++;
				} else {
					wb_frame_num = disp_fifo[wb_fifo_ptr];
					wb_fifo_ptr++;
				}
			}
		} else		//IP֡
		{
			if (first_frame == 1)	//??һ֡????ʼ??
			{
				wb_frame_num = 0;
				wb_frame_num_ip = 0;
				wb_flag = 1;
				forward_frame = 0;
				backward_frame = 0;
				frame_odd = 1;
				field_flag = 0;
				frame_num = 0;

				wb_fifo_type[0] = 0;
				wb_fifo_type[1] = 0;
				wb_fifo_type[2] = 0;
				wb_fifo_type[3] = 0;
				disp_fifo_ptr = 0;
				wb_fifo_ptr = 0;
				skip_wb_frame_num = 4;
				ip_num = 0;

				prog_seq_ip = prog_seq;
				prog_frame_ip = prog_frame;
				tff_ip = tff;
				rff_ip = rff;
				pic_str_ip = pic_str;
				video_type_ip = code_type;

				last_skip_ip_flag = skip_ip_flag;
				skip_ip_status = 0;

				open_flag = 0;	//chenzhsh

				lit_pic_num = 0;

				//           temp            = *REPEAT_MODE;       //repeat_one_frame_mode????
				temp = videodisp_0_reg->pts_config;
				temp = temp & 0xfdffffff;
				//            *REPEAT_MODE    = temp;
				videodisp_0_reg->pts_config = temp;

				//            temp            = *LIT_PIC_MODE;      //Сͼ??Ӳ??????
				temp = videodisp_0_reg->little_pic_mode;	//Сͼ??Ӳ??????
				temp = temp & 0xfffffff3;
				//            *LIT_PIC_MODE   = temp;
				videodisp_0_reg->little_pic_mode = temp;

			} else {
				last_prog_seq = prog_seq_ip;
				last_prog_frame = prog_frame_ip;
				last_rff = rff_ip;
				last_tff = tff_ip;
				last_pic_str = pic_str_ip;
				last_wb_frame_num = wb_frame_num_ip;
				last_video_type = video_type_ip;

				if (wb_flag < 4) {
					wb_frame_num = wb_flag;
					wb_frame_num_ip = wb_flag;
					wb_flag++;
				} else {
					if (skip_wb_frame_num != 4) {
						wb_frame_num = skip_wb_frame_num;
						wb_frame_num_ip = skip_wb_frame_num;
						//printf("skip_wb_frame_num=%d\n",skip_wb_frame_num);
						skip_wb_frame_num = 4;
					} else {
						wb_frame_num = disp_fifo[wb_fifo_ptr];
						wb_frame_num_ip = disp_fifo[wb_fifo_ptr];
						//printf("wb_fifo_ptr=%d,wb_frame_num=%d\n",wb_fifo_ptr,wb_frame_num);
						wb_fifo_ptr++;
					}
				}

				forward_frame = backward_frame;
				backward_frame = wb_frame_num;

				prog_seq_ip = prog_seq;
				prog_frame_ip = prog_frame;
				tff_ip = tff;
				rff_ip = rff;
				pic_str_ip = pic_str;
				video_type_ip = code_type;
			}
		}
#if 1
		//Ϊ??????????֡??ת??????Ӳ??ִ??
		//    if((pDcbVideo->VideoForceConvert)==F2997_P || (pDcbVideo->VideoForceConvert)==F30_P)
		if (fr_change_mode == F2997_P || fr_change_mode == F30_P) {
			if (movie_mode != 1)	//?ǵ?Ӱģʽ??????????ת??????Ȼ??????
			{
				//            *FRAME_RATE_CHANGE  = 21;   //5 + (0<<3) + (1<<4),Ӳ????֡??ÿ5֡??1֡
				videodisp_0_reg->frame_rate_adj = 21;
			} else {
				//            *FRAME_RATE_CHANGE  = 13;
				videodisp_0_reg->frame_rate_adj = 13;
			}
		}
		//    else if((pDcbVideo->VideoForceConvert)==F24_N)
		else if (fr_change_mode == F24_N) {
			//     *FRAME_RATE_CHANGE  = 30;   //6 + (1<<3) + (1<<4),Ӳ???ظ?֡??ÿ6֡?ظ?1֡
			videodisp_0_reg->frame_rate_adj = 30;
		}
		//    else if((pDcbVideo->VideoForceConvert)==F25_N)
		else if (fr_change_mode == F25_N) {
			//      *FRAME_RATE_CHANGE  = 29;   //5 + (1<<3) + (1<<4),Ӳ???ظ?֡??ÿ5֡?ظ?1֡
			videodisp_0_reg->frame_rate_adj = 29;
		} else {
			//     *FRAME_RATE_CHANGE  = 13;   //5 + (1<<3) + (0<<4),ֹͣ֡??ת??
			videodisp_0_reg->frame_rate_adj = 13;
		}
#endif

		if (frame_num <= 50)	//֡??ת??ʱС??
			frame_num++;

		if (frame_num >= 0 && frame_num <= 10) {
			//        temp    = *LIT_PIC_MODE;
			temp = videodisp_0_reg->little_pic_mode;

			temp = (temp & 0x10) >> 4;
			if (temp == 1)
				lit_pic_num++;

			if (frame_num == 10)	//????????5֡??С?ߴ?,??ô????Сͼ??ʾ
			{
				if (lit_pic_num >= 5) {
					//            temp            = *LIT_PIC_MODE;
					temp = videodisp_0_reg->little_pic_mode;
					temp = temp | 0xc;
					//            *LIT_PIC_MODE   = temp;
					videodisp_0_reg->little_pic_mode = temp;
				} else {
					//            temp            = *LIT_PIC_MODE;
					temp = videodisp_0_reg->little_pic_mode;
					temp = temp | 0x8;
					//              *LIT_PIC_MODE    = temp;
					videodisp_0_reg->little_pic_mode = temp;
				}
			}
		}

		if (frame_num == 30) {
			//        temp    = *REPEAT_MODE;        //repeat_one_frame_mode??1
			temp = videodisp_0_reg->pts_config;
			temp = temp | (1 << 25);
			//        *REPEAT_MODE    = temp;
			videodisp_0_reg->pts_config = temp;
		}
		//??дfifo
		if (first_frame == 0)	//???????ǵ?һ֡????ʼ??дfifo
		{
			if (open_flag == 1) {
				//             *PP_ENABLE    = 1;
				videodisp_0_reg->pp_enable = 1;
				open_flag = 0;
			}
			if (frame_num == 2) {
				if (code_type == 1 || code_type == 2) {
					//         *PP_ENABLE    = 1;
					videodisp_0_reg->pp_enable = 1;
				} else
					open_flag = 1;
			}

			temp = (wb_frame_num << 6) + (forward_frame << 3) + backward_frame;
			//       *DISP_CONTROL    = temp;
			videodisp_0_reg->disp_control = temp;

			wb_fifo_type[wb_frame_num] = code_type;

			if (code_type == 3) {
				tff_cur = tff;
				rff_cur = rff;
				prog_seq_cur = prog_seq;
				prog_frame_cur = prog_frame;
				wb_frame_cur = wb_frame_num;
				wb_fra = wb_frame_num;
				pic_str_cur = pic_str;
				v_type = code_type;

				frame_odd = 1 ^ frame_odd;
			} else if (skip_ip_flag != last_skip_ip_flag)	//Ҫ????IP֡???ѵ?ǰ֡????fifo
			{
				tff_cur = tff;
				rff_cur = rff;
				prog_seq_cur = prog_seq;
				prog_frame_cur = prog_frame;
				wb_frame_cur = wb_frame_num;
				wb_fra = wb_frame_num;
				pic_str_cur = pic_str;
				v_type = code_type;

				frame_odd = 1 ^ frame_odd;

				//??ǰ??֡??flag
				if (forward_frame == 0) {
					//           *FRAME0_FLAG = 1;
					videodisp_0_reg->frame_wb_flag0 = 1;
				} else if (forward_frame == 1) {
					//  *FRAME1_FLAG = 1;
					videodisp_0_reg->frame_wb_flag1 = 1;
				} else if (forward_frame == 2) {
					//    *FRAME2_FLAG = 1;
					videodisp_0_reg->frame_wb_flag2 = 1;
				} else	//if(forward_frame==1)
				{
					//    *FRAME3_FLAG = 1;
					videodisp_0_reg->frame_wb_flag3 = 1;
				}
				skip_ip_status = 1;
			} else {
				tff_cur = last_tff;
				rff_cur = last_rff;
				prog_seq_cur = last_prog_seq;
				prog_frame_cur = last_prog_frame;
				wb_frame_cur = last_wb_frame_num;
				wb_fra = last_wb_frame_num;
				pic_str_cur = last_pic_str;
				v_type = last_video_type;

				if (skip_ip_status != 2)	//??????һ֡??????IP֡????ǰ?޲???
					frame_odd = 1 ^ frame_odd;
			}

			if (pic_str_cur == TOP_FIELD)	//??ͼ??????
			{
				if (field_flag == 0) {
					top_field_num = 1;
					btm_field_num = 1;
					disp_order = 1;	//????˳??TB     01
				} else {
					top_field_num = 2;
					btm_field_num = 1;
					disp_order = 3;	//????˳??TTB    011???????׳???λ????
				}
			} else if (pic_str_cur == BTM_FIELD)	//??ͼ???׳?
			{
				if (field_flag == 0) {
					top_field_num = 1;
					btm_field_num = 2;
					disp_order = 4;	//????˳??BBT    100???????׳???λ????
				} else {
					top_field_num = 1;
					btm_field_num = 1;
					disp_order = 1;	//????˳??BT    01
				}
			} else if (field_flag == 0)	//֡ͼ??????��Ӧ???Ȳ??Ŷ???
			{
				if (prog_seq_cur == 1 && prog_frame_cur == 1)	//??֡????ʽ????
				{
					if (rff_cur == 0 && tff_cur == 0)	//????1֡
					{
						top_field_num = 1;
						btm_field_num = 1;
						disp_order = 1;	//????˳??TB    01
					} else if (rff_cur == 1 && tff_cur == 0)	//????2֡
					{
						top_field_num = 2;
						btm_field_num = 2;
						disp_order = 3;	//????˳??TBTB    0101
					} else if (rff_cur == 1 && tff_cur == 1)	//????3֡
					{
						top_field_num = 3;
						btm_field_num = 3;
						disp_order = 21;	//????˳??TBTBTB 010101
					} else	//if(rff==0 && tff==1)           //?????ϲ?????????
					{
						//MPEG1??????????
						top_field_num = 1;
						btm_field_num = 1;
						disp_order = 1;	//????˳??TB    01
					}
				} else if (tff_cur == 1)	//?Գ?????ʽ???ţ??????Ȳ?
				{
					if (rff_cur == 1)	//?ظ???һ??
					{
						top_field_num = 2;
						btm_field_num = 1;
						disp_order = 5;	//????˳??TBT    101
					} else	//???ظ???һ??
					{
						top_field_num = 1;
						btm_field_num = 1;
						disp_order = 1;	//????˳??TB    01
					}
				} else	//?׳??Ȳ?
				{
					if (rff_cur == 1)	//?ظ???
					{
						top_field_num = 1;
						btm_field_num = 3;
						disp_order = 4;	//????˳??BBTB  0100--???׳???λ????

					} else	//???ظ???
					{
						top_field_num = 1;
						btm_field_num = 2;
						disp_order = 4;	//????˳??BBT   100--???׳???λ????
					}
				}
			} else		//if(field_flag==1)                      //֡ͼ??????��Ӧ???Ȳ??ŵ׳?
			{
				if (prog_seq_cur == 1 && prog_frame_cur == 1)	//??֡??ʽ????
				{
					if (rff_cur == 0 && tff_cur == 0)	//????1֡
					{
						top_field_num = 1;
						btm_field_num = 2;
						disp_order = 2;	//????˳??BTB    010--???׳???λ????
					} else if (rff_cur == 1 && tff_cur == 0)	//????2֡?????׳???λ????
					{
						top_field_num = 2;
						btm_field_num = 3;
						disp_order = 10;	//????˳??BTBTB 01010--???׳???λ????
					} else if (rff_cur == 1 && tff_cur == 1)	//????3֡?????׳???λ????
					{
						top_field_num = 3;
						btm_field_num = 4;
						disp_order = 42;	//????˳??BTBTBTB 0101010--???׳???λ????
					} else	//if(rff==0 && tff==1)            //?????ϲ?????????
					{
						//MPEG1??????????
						top_field_num = 1;
						btm_field_num = 1;
						disp_order = 1;	//????˳??TB    01
					}
				} else if (tff_cur == 1)	//?????Ȳ?
				{
					if (rff_cur == 1)	//?ظ???һ??
					{
						top_field_num = 3;
						btm_field_num = 1;
						disp_order = 11;	//????˳??TTBT  1011--???׳???λ????
					} else	//???ظ?
					{
						top_field_num = 2;
						btm_field_num = 1;
						disp_order = 3;	//????˳??TTB  011--???׳???λ????
					}
				} else	//?׳??Ȳ?
				{
					if (rff_cur == 1)	//?ظ???һ??
					{
						top_field_num = 1;
						btm_field_num = 2;
						disp_order = 2;	//????˳??BTB    010
					} else	//????Ҫ?ظ???һ??
					{
						top_field_num = 1;
						btm_field_num = 1;
						disp_order = 2;	//????˳??BT   10
					}
				}
			}

			if (skip_ip_status == 2 && code_type != 3)	//?ϸ?IP֡???????ģ??ҵ?ǰ֡????B֡???޲???
			{
				skip_ip_status = 0;
			} else {
				if (frame_num <= 5) {
					disp_order = 0xffff;
					//д????fifo
					for (wr_field_num = 0; wr_field_num < (top_field_num + btm_field_num); wr_field_num++) {
						temp = frame_odd + (0 << 1) + ((top_field_num + btm_field_num) << 4)
							+ (((disp_order & (1 << wr_field_num)) >> wr_field_num) << 7)
							+ (wb_frame_cur << 8);

						//       *DISP_FIFO    = temp;
						videodisp_0_reg->disp_fifo = temp;
					}
				} else {
#if 1
					//      if((pDcbVideo->VideoForceConvert)==F2997_P || (pDcbVideo->VideoForceConvert)==F30_P)
					if (fr_change_mode == F2997_P || fr_change_mode == F30_P) {
						if (movie_mode == 1)	//N-??P?????ǵ?Ӱ
						{
							if (field_flag == 1)
								disp_order = 0x2;
							else
								disp_order = 0x1;
							top_field_num = 1;
							btm_field_num = 1;
						}
					}
#endif

					//д????fifo
					for (wr_field_num = 0; wr_field_num < (top_field_num + btm_field_num); wr_field_num++) {
						temp = frame_odd + (btm_field_num << 1) + (top_field_num << 4)
							+ (((disp_order & (1 << wr_field_num)) >> wr_field_num) << 7)
							+ (wb_frame_cur << 8);

						//        *DISP_FIFO    = temp;
						videodisp_0_reg->disp_fifo = temp;
					}
				}

				if ((top_field_num + btm_field_num) % 2 == 1) {
					field_flag = 1 ^ field_flag;
				}

				if (skip_ip_status == 1) {
					disp_fifo[disp_fifo_ptr] = last_wb_frame_num;
					disp_fifo_type[disp_fifo_ptr] = last_video_type;
					disp_fifo_ptr++;
				}
				disp_fifo[disp_fifo_ptr] = wb_fra;
				disp_fifo_type[disp_fifo_ptr] = v_type;
				disp_fifo_ptr++;
			}

			//????ref_start_mask,wb_start_mask
			//        *START_MASK    = 1;
			videodisp_0_reg->start_mask = 1;
			//????Ƶ֡??ʼ?ж?
			// *VIDEO_VID_INT    = 0x20;
		} else {		//????ref_start_mask,wb_start_mask
			//       *START_MASK    = 1;
			videodisp_0_reg->start_mask = 1;
			//????Ƶ֡??ʼ?ж?
			// *VIDEO_VID_INT    = 0x20;
		}

		if (skip_ip_status == 1) {
			skip_ip_status = 2;
		}

		last_skip_ip_flag = skip_ip_flag;


		// 为了控制logo播放时机
		//show_logo_active();
		show_logo_active();
}

static void dec_link_buffer(unsigned int esv_start,unsigned int esv_size)
{
	unsigned int start_addr,end_addr;
	unsigned char buf_id;

	start_addr = esv_start;
	end_addr = (esv_size+esv_start-1);
	buf_id = (ESV_CHANNEL_ID + 1);

	start_addr = (start_addr & DISP_BUF_ADDR_MASK) >> 10;
	end_addr = (end_addr & DISP_BUF_ADDR_MASK) >> 10;

	// esv0
	DISP_SET_ESV_SADDR(videodisp_0_reg, start_addr);
	DISP_SET_ESV_EADDR(videodisp_0_reg, end_addr);
	*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x8e0) &= ~(0xFF << 0);
	*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x8e0) |= (buf_id << 0);
	*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x8e0) &= ~(0x01 << 24);

	// frame
	assign_frame_buf();

	//	DISP_VIDEO_ENABLE_P0(videodisp_ctrl_reg);
}

static void dec_init(void)
{
	//clear id
	*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x8e0) = 0;

	//default: free run
	DISP_CLR_VPTS_ADJ_EN(videodisp_0_reg);

	videodec_0_reg->video_ctrl &= ~(1 << 15);

	// p0 & p1 disable
	DISP_VIDEO_DISABLE_P0(videodisp_ctrl_reg);
}

static void dec_cleanup(void)
{
	DISP_PP_DISABLE(videodisp_0_reg);
	DISP_CLR_DISP_CONTROL(videodisp_0_reg);

	DISP_CLR_VPTS_ADJ_EN(videodisp_0_reg);
	videodec_0_reg->video_ctrl &= ~(1 << 15);
}

static void dec_config(unsigned int pts_insert,unsigned int pts_sync)
{
	if(pts_sync)
	{
		DISP_SET_VPTS_ADJ_EN(videodisp_0_reg);
	}
	else
	{
		DISP_CLR_VPTS_ADJ_EN(videodisp_0_reg);
	}
	videodec_0_reg->video_ctrl &= ~(1 << 15);
	*(volatile unsigned int *)(VIDEO_DISP_0_BASE_ADDR + 0x5c) &= ~(1 << 29);

}

static void dec_run(void)
{
	unsigned int i;

	DISP_CLR_DISP_CONTROL(videodisp_0_reg);
	DISP_PP_DISABLE(videodisp_0_reg);

	DISP_VIDEO_ENABLE_P0(videodisp_ctrl_reg);

	//VPU ?л???MPEG2
	//*(volatile unsigned int*)(REG_BASE_VPU + 0x60) &= ~(1 << 19);
	*(volatile unsigned int*)(REG_BASE_VPU + BUFF_CTRL2) &= ~(1 << 19);

	//?ȸ?λ??Ƶ???ȸ?λdisp
	config_reg->cfg_mpeg_hot_reset_set = ((1 << 14) | (1 << 31));
	for(i=0;i<0x1000;i++);
	//?????ȸ?λ??Ƶ???ȸ?λdisp
	config_reg->cfg_mpeg_hot_reset_clr = ((1 << 14) | (1 << 31));

	VIDEO_START_DECODE(videodec_0_reg);
}

static void dec_stop(void)
{
	DISP_VIDEO_DISABLE_P0(videodisp_ctrl_reg);

	VIDEO_STOP_DECODE(videodec_0_reg);
}

void vout_pin_conf(unsigned char *pin_info)
{
	unsigned int i;

	for(i = 0; i < 2; i++)
	{
		if(pin_info[i] == 0xdf)
			return;

		switch((pin_info[i] >> 5) & 0x3)
		{
			case 0:
				{
					*(volatile unsigned long*)(REG_BASE_gpio1 + GPIO_DIR_CFG) |= 1<<(pin_info[i] & 0x1f);
					if(pin_info[i] & 0x80)
					{
						*(volatile unsigned long*)(REG_BASE_gpio1 + GPIO_OUTOUT_SET) = 1<<(pin_info[i] & 0x1f);
					}
					else
					{
						*(volatile unsigned long*)(REG_BASE_gpio1 + GPIO_OUTOUT_CLR) = 1<<(pin_info[i] & 0x1f);
					}

				}
				break;
				//port a
			case 1:
				{
					*(volatile unsigned long*)(REG_BASE_gpio2 + GPIO_DIR_CFG) |= 1<<(pin_info[i] & 0x1f);
					if(pin_info[i] & 0x80)
					{
						*(volatile unsigned long*)(REG_BASE_gpio2 + GPIO_OUTOUT_SET) = 1<<(pin_info[i] & 0x1f);
					}
					else
					{
						*(volatile unsigned long*)(REG_BASE_gpio2 + GPIO_OUTOUT_CLR) = 1<<(pin_info[i] & 0x1f);
					}
				}
				break;
				//port b
			case 2:
				{
					*(volatile unsigned long*)(REG_BASE_gpio3 + GPIO_DIR_CFG) |= 1<<(pin_info[i] & 0x1f);
					if(pin_info[i] & 0x80)
					{
						*(volatile unsigned long*)(REG_BASE_gpio3 + GPIO_OUTOUT_SET) = 1<<(pin_info[i] & 0x1f);
					}
					else
					{
						*(volatile unsigned long*)(REG_BASE_gpio3 + GPIO_OUTOUT_CLR) = 1<<(pin_info[i] & 0x1f);
					}
				}
				break;
				//port c
			default :
				break;
		}
	}
}
static void vout_clk_conf(int clk_type,int div_en,int dto)
{
	if(clk_type == 0)
	{
		*(volatile unsigned long*)0x50a170 &= ~(1<<12);   //dve freq from xtal
		udelay(10);
	}

	if(div_en)
	{
		*(volatile unsigned long*)0x50a024 |= (1<<7);  //enable clk div
	}
	else
	{
		*(volatile unsigned long*)0x50a024 &= ~(1<<7);
	}

	udelay(10);
	*(volatile unsigned long*)0x50a0c8  = dto;   //dve pll value

	if(clk_type != 0)
	{
		*(volatile unsigned long*)0x50a170 |= (1<<12);
	}

	udelay(100);
	*(volatile unsigned long*)0x50a010  = 1<<22;

	udelay(10);
	*(volatile unsigned long*)0x50a014  = 1<<22;

	udelay(10);

}

static void vout_dac_conf(VideoOutputInit Output)
{
	*(volatile unsigned long*)(TV_BASE_ADDR) &= ~(0x1f<<24);
	*(volatile unsigned long*)(TV_BASE_ADDR) &= ~(0x7<<16);

	switch(Output.VideoOutputInterface) {

		case VIDEO_OUTPUT_RCA:
			// CVBS Y C CVBS (CVBS for RCA)
			*(volatile unsigned long*)(TV_BASE_ADDR) |= (2<<16);
			*(volatile unsigned long*)(TV_BASE_ADDR) |= (12<<24);
			break;

		case VIDEO_OUTPUT_SCART_RGB:
		case VIDEO_OUTPUT_SCART_CVBS:
			*(volatile unsigned long*)(TV_BASE_ADDR) |= (2<<16);
			*(volatile unsigned long*)(TV_BASE_ADDR) |= (12<<24);
			break;

		case VIDEO_OUTPUT_SVIDEO_CVBS:
			*(volatile unsigned long*)(TV_BASE_ADDR) &= ~(0x1f<<24);
			*(volatile unsigned long*)(TV_BASE_ADDR) &= ~(0x7<<16);
			break;

		case VIDEO_OUTPUT_CVBS_CVBS:
			*(volatile unsigned long*)(TV_BASE_ADDR) |= (Output.VideoOutputDacMode << 24);
			break;

		case VIDEO_OUTPUT_YUV:
			/*
			 * Maybe HDTV_R_G_B_R + Y_Pb_Pr_Y + Y_Cb_Cr_CVBS
			 * HDTV_R_G_B_R :  1080I??720P??1080P
			 * Y_Pb_Pr_Y : YPBPR_480P??YPBPR_576P
			 * Y_Cb_Cr_CVBS : YCBCR_480I??YCBCR_576I
			 */
			switch(Output.VideoOutputMode){
				case VIDEO_OUTPUT_YCBCR_480I:
				case VIDEO_OUTPUT_YCBCR_576I:
					//Y_Cb_Cr_CVBS : YCBCR_480I??YCBCR_576I
					*(volatile unsigned long*)(TV_BASE_ADDR) |= (1<<16);
					break;
				case VIDEO_OUTPUT_YPBPR_480P:
				case VIDEO_OUTPUT_YPBPR_576P:
					//Y_Pb_Pr_Y : YPBPR_480P??YPBPR_576P
					*(volatile unsigned long*)(TV_BASE_ADDR) |= (3<<16);

					//Y·?��???Ч?????ź?
					//videoout_reg->tv_ctrl |= (1 << 15);
					//videoout_reg->tv_ctrl &= ~(0xFF << 7);
					break;
				case VIDEO_OUTPUT_YCBCR_1080I_50HZ:
				case VIDEO_OUTPUT_YCBCR_1080I_60HZ:
				case VIDEO_OUTPUT_YPBPR_720P_50HZ:
				case VIDEO_OUTPUT_YPBPR_720P_60HZ:
				case VIDEO_OUTPUT_YPBPR_1080P_50HZ:
				case VIDEO_OUTPUT_YPBPR_1080P_60HZ:
					//HDTV_R_G_B_R :  1080I??720P??1080P
					*(volatile unsigned long*)(TV_BASE_ADDR) |= (5<<16);
					//HDTV_OUT_MODE ѡ??Y PB PR ??????ѡ?? R G B
					/*
					   2'd0 : SMPTE YUV ???? (??·???ݾ?????ͬ???ź?)
					   2'd1 : EIA-770 YUV ???? (??Y·???ݾ???ͬ???ź?)
					   2'd2 : RGB ????        (??·???ݾ?????ͬ???ź?)
					   2'd2 : RGB ????       ??ʹ???ⲿͬ???źţ??ڲ?û??ͬ???źţ?
					   */
					*(volatile unsigned long*)(TV_BASE_ADDR + 0x54) &= ~(0x03 << 23);
					break;
				default:
					printf("%s(),unsupport\n", __func__);
					return;
			}

			break;
		default:
			printf("%s(),unsupport\n", __func__);
			return;
	}
}

static void vout_config(VideoOutputInit Output)
{
#if 1

	switch(Output.VideoOutputInterface)
	{
		case VIDEO_OUTPUT_RCA:
		case VIDEO_OUTPUT_YUV:
		case VIDEO_OUTPUT_SCART_RGB:
		case VIDEO_OUTPUT_SCART_CVBS:
		case VIDEO_OUTPUT_SVIDEO_CVBS:
		case VIDEO_OUTPUT_CVBS_CVBS:
			switch(Output.VideoOutputMode)
			{
				case VIDEO_OUTPUT_PAL:
				case VIDEO_OUTPUT_PAL_M:
				case VIDEO_OUTPUT_PAL_N:
				case VIDEO_OUTPUT_PAL_NC:
					gx3110_videoout_pal_config(Output.VideoOutputMode);
					vout_clk_conf(0,1,0);
					break;

				case VIDEO_OUTPUT_NTSC_M:
				case VIDEO_OUTPUT_NTSC_443:
					gx3110_videoout_ntsc_config(Output.VideoOutputMode);
					vout_clk_conf(0,1,0);
					break;

				case VIDEO_OUTPUT_YCBCR_480I:
				case VIDEO_OUTPUT_YCBCR_576I:
					vout_clk_conf(0,1,0);
					gx3110_videoout_ycbcr_config(Output.VideoOutputMode);
					break;

				case VIDEO_OUTPUT_YCBCR_1080I_50HZ:
				case VIDEO_OUTPUT_YCBCR_1080I_60HZ:
					vout_clk_conf(1,0,0xe963);
					gx3110_videoout_ycbcr_config(Output.VideoOutputMode);
					break;

				case VIDEO_OUTPUT_YPBPR_480P:
				case VIDEO_OUTPUT_YPBPR_576P:
					vout_clk_conf(1,1,0xe948);
					gx3110_videoout_ypbpr_config(Output.VideoOutputMode);
					break;

				case VIDEO_OUTPUT_YPBPR_720P_50HZ:
				case VIDEO_OUTPUT_YPBPR_720P_60HZ:
				case VIDEO_OUTPUT_YPBPR_1080P_50HZ:
				case VIDEO_OUTPUT_YPBPR_1080P_60HZ:
					vout_clk_conf(1,0,0xe963);
					gx3110_videoout_ypbpr_config(Output.VideoOutputMode);
					break;

				default:
					printf("%s(),un-supported.\n", __func__);
					return;
			}
			break;
		default:
			sout_height = 576;
			sout_width = 720;
			return;
	}
	vout_pin_conf(Output.GPIOBit);
	vout_dac_conf(Output);
#else
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x00) = 0x00010000;//0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x04) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x08) = 0x0097D47E;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x0c) = 0x000D1671;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x10) = 0x00781E14;//0x00781E13;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x14) = 0x00F0A616;//0x00B0A610;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x18) = 0x25D05940;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x1c) = 0x1EC39102;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x20) = 0x20885218;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x24) = 0x2010F094;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x28) = 0x00050800;//0x00052000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x2c) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x30) = 0x6B954141;//0x6B953F3F;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x34) = 0x00054137;//0x00053F37;//0x00003F37;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x38) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x3c) = 0x00000094;//0x00000090;//0x00000093;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x40) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x44) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x48) = 0x000000d2;//0x000000CC;//0x000000D0;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x4c) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x50) = 0x00004024;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x54) = 0x001604B0;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x58) = 0x0081FAE0;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x5c) = 0x06400000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x60) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x64) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x68) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x6c) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x70) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x74) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x78) = 0xaaaaaaaa;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x7c) = 0x000000A9;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x80) = 0x00000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x84) = 0x04000002;//0x04000000;//0x04000000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x88) = 0x10002000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x8c) = 0x40006001;//0x40006082;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x90) = 0xA001B081;//0xA000B082;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x94) = 0xD000F000;//0xD081F000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x98) = 0x4C2D7C00;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0x9c) = 0x0000B136;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xa0) = 0x0162C6BF;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xa4) = 0x00002271;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xa8) = 0x0000002C;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xac) = 0x00025625;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xb0) = 0x00004AC4;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xb4) = 0x00001135;//0x00001135;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xb8) = 0x000A726E;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xbc) = 0x0009BA70;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xc0) = 0x000A7A6F;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xc4) = 0x00000000;//0x00000001;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xc8) = 0x10002000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xcc) = 0x40006082;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xd0) = 0xA000B082;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xd4) = 0xD081F000;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xd8) = 0x10040100;
	*(volatile unsigned int *)(TV_BASE_ADDR + 0xdc) = 0x00000000;

	return;
#endif
}

//?????????µ?????ϵ????
static unsigned int sPhaseNomal[64] =
{
	0x00ff00/*0x808000*/,   0x7e8200,   0x7c8400,   0x7a8600,
	0x788800,   0x768a00,   0x748c00,   0x728e00,
	0x709000,   0x6e9200,   0x6c9400,   0x6a9600,
	0x689800,   0x669a00,   0x649c00,   0x629e00,
	0x60a000,   0x5ea200,   0x5ca400,   0x5aa600,
	0x58a800,   0x56aa00,   0x54ac00,   0x52ae00,
	0x50b000,   0x4eb200,   0x4cb400,   0x4ab600,
	0x48b800,   0x46ba00,   0x44bc00,   0x42be00,
	0x40c000,   0x3ec200,   0x3cc400,   0x3ac600,
	0x38c800,   0x36ca00,   0x34cc00,   0x32ce00,
	0x30d000,   0x2ed200,   0x2cd400,   0x2ad600,
	0x28d800,   0x26da00,   0x24dc00,   0x22de00,
	0x20e000,   0x1ee200,   0x1ce400,   0x1ae600,
	0x18e800,   0x16ea00,   0x14ec00,   0x12ee00,
	0x10f000,   0x0ef200,   0x0cf400,   0x0af600,
	0x08f800,   0x06fa00,   0x04fc00,   0x02fe00
};

//?Ŵ?ģʽ?µ?????ϵ????
static unsigned int sPhaseZoomIn[64] =
{
	0x60c020,   0x5ec11f,   0x5cc31f,   0x5ac51f,
	0x58c71f,   0x56c91f,   0x54cb1f,   0x52cd1f,
	0x50cf1f,   0x4ed01f,   0x4cd21f,   0x4ad41f,
	0x49d51e,   0x47d71e,   0x45d81e,   0x43da1e,
	0x42dc1e,   0x40dd1d,   0x3ede1d,   0x3ce01d,
	0x3be11c,   0x39e31c,   0x37e41c,   0x36e51b,
	0x34e71b,   0x32e81b,   0x31e91a,   0x2fea1a,
	0x2eeb19,   0x2cec19,   0x2bed18,   0x29ee18,
	0x28f018,   0x26f017,   0x25f116,   0x23f216,
	0x22f315,   0x20f415,   0x1ff514,   0x1df614,
	0x1cf713,   0x1bf712,   0x19f812,   0x18f911,
	0x17f910,   0x15fa10,   0x14fa0f,   0x13fb0e,
	0x12fc0e,   0x10fc0d,   0x0ffc0c,   0x0efd0b,
	0x0dfd0a,   0x0bfe0a,   0x0afe09,   0x09fe08,
	0x08ff07,   0x07ff06,   0x06ff05,   0x05ff04,
	0x04ff03,   0x03ff02,   0x02ff01,   0x01ff00
};

//??Сģʽ?µ?????ϵ????
static unsigned int sPhaseZoomOut[64] =
{
	0x7f8000,   0x5f8020,   0x5f8021,   0x5e8021,
	0x5e8022,   0x5d8022,   0x5d8023,   0x5c8023,
	0x5c8024,   0x5b8024,   0x5b8025,   0x5a8025,
	0x5a8026,   0x598026,   0x598027,   0x588027,
	0x588028,   0x578028,   0x578029,   0x568029,
	0x56802a,   0x55802a,   0x55802b,   0x54802b,
	0x54802c,   0x53802c,   0x53802d,   0x52802d,
	0x52802e,   0x51802e,   0x51802f,   0x50802f,
	0x508030,   0x4f8030,   0x4f8031,   0x4e8031,
	0x4e8032,   0x4d8032,   0x4d8033,   0x4c8033,
	0x4c8034,   0x4b8034,   0x4b8035,   0x4a8035,
	0x4a8036,   0x498036,   0x498037,   0x488037,
	0x488038,   0x478038,   0x478039,   0x468039,
	0x46803a,   0x45803a,   0x45803b,   0x44803b,
	0x44803c,   0x43803c,   0x43803d,   0x42803d,
	0x42803e,   0x41803e,   0x41803f,   0x40803f
};

static void vpu_init(void)
{
#define MAX_XRES            (720)
#define MAX_YRES            (576)
	unsigned int reg;

	*(volatile unsigned int *)(REG_BASE_VPU + 0x00) &= ~1;
	*(volatile unsigned int *)(REG_BASE_VPU + 0x28) &= ~1;

	//VPU_SET_BUFF_STATE_DELAY(gx3110vpu_reg->rBUFF_CTRL2, 0x40);
	reg = __raw_readl(REG_BASE_VPU + BUFF_CTRL2);
	reg &= ~(0xff << BIT_BUFF_STATE_DELAY);
	reg |= (0x40 << BIT_BUFF_STATE_DELAY);
	__raw_writel(reg, REG_BASE_VPU + BUFF_CTRL2);

	//VPU_VPP_SET_BUFFER_REQ_DATA_LEN(gx3110vpu_reg->rBUFF_CTRL1, 0x40);
	//VPU_SPP_SET_BUFFER_REQ_DATA_LEN(gx3110vpu_reg->rBUFF_CTRL1, 0x40);
	reg = __raw_readl(REG_BASE_VPU + BUFF_CTRL1);
	reg &= ~((0x7FF << BIT_VPP_REQ_DATA_LEN) | (0x7FF << BIT_SPP_REQ_DATA_LEN));
	reg |= ((0x40 << BIT_VPP_REQ_DATA_LEN) | (0x40 << BIT_SPP_REQ_DATA_LEN));
	__raw_writel(reg, REG_BASE_VPU + BUFF_CTRL1);

	//VPU_VPP_SET_VZOOM(gx3110vpu_reg->rPP_ZOOM, 0x80);
	//VPU_VPP_SET_HZOOM(gx3110vpu_reg->rPP_ZOOM, 0x80);
	reg = __raw_readl(REG_BASE_VPU + PP_ZOOM);
	reg &= ~((0x3FF << BIT_VPP_V_ZOOM) | (0x3FF << BIT_VPP_H_ZOOM));
	reg |= ((0x80 << BIT_VPP_V_ZOOM) | (0x80 << BIT_VPP_H_ZOOM));
	__raw_writel(reg, REG_BASE_VPU + PP_ZOOM);

	//VPU_VPP_SET_WIDTH(gx3110vpu_reg->rPP_SIZE, MAX_XRES);
	//VPU_VPP_SET_HEIGHT(gx3110vpu_reg->rPP_SIZE, MAX_YRES);
	reg = __raw_readl(REG_BASE_VPU + PP_SIZE);
	reg &= ~((0x3FF << BIT_VPP_WIDTH) | (0x3FF << BIT_VPP_HEIGHT));
	reg |= ((0x80 << BIT_VPP_WIDTH) | (0x80 << BIT_VPP_HEIGHT));
	__raw_writel(reg, REG_BASE_VPU + PP_SIZE);

	//VPU_VPP_SET_FIELD_START_MODE_FIELD(gx3110vpu_reg->rPP_CTRL);
	reg = __raw_readl(REG_BASE_VPU + PP_CTRL);
	reg |= (0x1 << BIT_VPP_FIELD_START);
	__raw_writel(reg, REG_BASE_VPU + PP_CTRL);

	reg = __raw_readl(REG_BASE_VPU + OSD_CTRL);
	reg &= ~(0x1 << BIT_OSD_VISIBLE);
	__raw_writel(reg, REG_BASE_VPU + OSD_CTRL);

	reg = __raw_readl(REG_BASE_VPU + SPP_CTRL);
	reg &= ~(0x1 << BIT_SPP_MODE_EN);
	__raw_writel(reg, REG_BASE_VPU + SPP_CTRL);

	reg = __raw_readl(REG_BASE_VPU + PIC_CTRL);
	reg &= ~(0x1 << BIT_PIC_VISIBLE);
	__raw_writel(reg, REG_BASE_VPU + PIC_CTRL);


	return;
}

int vpu_view_port(GxAvRect * clip_rect, GxAvRect * view_rect)
{
#define VPP_ZOOM_OUT    0
#define VPP_ZOOM_IN     1
#define VPP_ZOOM_NORMAL 2
	unsigned short                  BufMod ;
	signed short                    PhaseMod =0;
	char                        	VDownScaleEn=0;
	char                       	HDownScaleEn=0;
	unsigned int                    ReqWidth;
	unsigned int                    ViewWidth;
	unsigned int                    Height;
	unsigned int                    SwitchX;
	unsigned int                    SwitchY;
	unsigned int                    VZoom=128;
	unsigned int                    HZoom=128;
	signed short                    VTBIAS = 0;
	signed short                    VBBIAS = 0;
	signed short                    HBIAS;
	unsigned short                  i;


	/* Set switch */
	SwitchX = (clip_rect->x )& (~((unsigned int)(0x3)));
	SwitchY = ((clip_rect->y>>1)& (~((unsigned int)(0x3)))) * 720;

	/*Set Hzoom*/
	HZoom   = ((clip_rect->width)<<7)/(view_rect->width);
	ReqWidth = (clip_rect->width)>>1;
	ViewWidth = (view_rect->width)>>1;

	if (((clip_rect->width) << 7) % (view_rect->width)) {
		HZoom -=1;
	}
	if(clip_rect->width == 720) { //fix chip bug ,when source width equals 720, request should minus 12
		ReqWidth = (clip_rect->width-12)>>1;
	}
	//Zoom <1/3  ==>Small Pic
	if (HZoom > 0x180){
		HZoom        = HZoom >> 1;
		ReqWidth     = ReqWidth >> 1;
		HDownScaleEn = 1;
	}
	else{
		HDownScaleEn = 0;
	}

	/*Set Vzoom*/
	if (clip_rect->height != 560){
		VZoom = (clip_rect->height<<7)/(view_rect->height);
	}
	else{
		VZoom = 128;
	}

	Height = (clip_rect->height >> 1) - 1;

	if (VZoom <= 0x180) {
		if (VZoom <= 0x100){
			BufMod = 0x1001;
		}
		else {
			if (clip_rect->height <= 288 &&
					view_rect->height > 500 ){
				BufMod = 0x1001;
			}
			else{
				BufMod = 0x1002;
			}
		}

		if (VZoom != 128) { //0x80
			Height -=2;
			if (clip_rect->height <= 400 && VZoom > 192){ //0xc0 --Сͼģʽ??VZoom???ٽ?ֵ
				VDownScaleEn = 1;
			}
			else{
				VDownScaleEn = 0;
			}
		}
	}
	else{
		BufMod = 0x1003;
		VZoom  = VZoom >> 1;
		VDownScaleEn = 1;
		Height = Height >> 1;
		if (VZoom != 128)
			Height -= 1;
	}

	if (VZoom < 128 ){
		if (clip_rect->height< 480)
		{
			/*sure vzoom is > 2*/
			if (VZoom > 2 ){
				VZoom = VZoom - 2 ;
			}/*-1 ??ʱ?򲻹?*/
		}else {
			if (VZoom > 1 ){
				VZoom = VZoom - 1 ;
			}
		}
	}
	/*add end*/

	if ((ReqWidth&((unsigned int)(0x01)))!=0){
		ReqWidth = (ReqWidth&((unsigned int)(~0x1)))+2;
	}
	ViewWidth = ViewWidth&((unsigned int)(~0x1));

	/*Set VBAS*/
	if (clip_rect->height > 288){
		VBBIAS = VZoom/2 - 64;
		if (VBBIAS>0){
			VTBIAS = 1;
		}
		else if(VBBIAS == 0){
			VTBIAS = 0;
		}
		else{
			VTBIAS = -(VBBIAS);
			VBBIAS = 1;
		}
	}
	else{
		VBBIAS = VZoom/2 ;
		if (VBBIAS == 64){
			VTBIAS = 0;
		}
		else{
			VTBIAS = 1;
		}
	}

	if(VBBIAS == 0x80){
		VBBIAS = 0x81;
	}
	if(VTBIAS == 0x80){
		VTBIAS = 0x81;
	}

	/*Set HBAS*/
	if (HZoom != 128) {
		HBIAS = 1;
	}
	else{
		HBIAS = 0;
	}

	if ((VZoom<128&&HZoom>=128)||((VZoom>=128)&&(HZoom<128)))
	{
		PhaseMod = VPP_ZOOM_NORMAL;
	}
	else
	{
		if (VZoom==128 || HZoom==128)
		{
			PhaseMod = VPP_ZOOM_NORMAL;
		}
		else
		{
			if (VZoom > 128)
			{
				PhaseMod = VPP_ZOOM_OUT;//??С
			}
			else
			{
				PhaseMod = VPP_ZOOM_NORMAL;//VPP_ZOOM_IN;
			}
		}
	}

	if(HZoom>0x180){
		HZoom = 0x180;
		return -1;
	}

	if(VZoom>0x180){
		VZoom = 0x180;
		return -1;
	}

	//????????????pp??ʾ??б????
	if(view_rect->width <= 150 && HZoom > 0xc0 && HDownScaleEn == 1) {
		ReqWidth -= 2;
	}

	udelay(10);
	VPU_VPP_SET_START_X(gx3110vpu_reg->rPP_POSITION, view_rect->x/2);
	VPU_VPP_SET_START_Y(gx3110vpu_reg->rPP_POSITION, view_rect->y/2);
	VPU_VPP_SET_SWITCH_X(gx3110vpu_reg->rPP_SWITCH, SwitchX);
	VPU_VPP_SET_SWITCH_Y(gx3110vpu_reg->rPP_SWITCH, SwitchY);
	VPU_VPP_SET_VZOOM(gx3110vpu_reg->rPP_ZOOM, VZoom);
	VPU_VPP_SET_HZOOM(gx3110vpu_reg->rPP_ZOOM, HZoom);

	VPU_VPP_SET_LINE_REQ_LENGTH(gx3110vpu_reg->rPP_LEN_PHASE, ReqWidth);
	VPU_VPP_SET_WIDTH(gx3110vpu_reg->rPP_SIZE, ViewWidth);
	VPU_VPP_SET_HEIGHT(gx3110vpu_reg->rPP_SIZE, Height);
	VPU_VPP_SET_VT_PHASE(gx3110vpu_reg->rPP_CTRL, VTBIAS);
	VPU_VPP_SET_VB_PHASE(gx3110vpu_reg->rPP_CTRL, VBBIAS);
	if (VDownScaleEn == 1)
		VPU_VPP_V_DOWNSCALE_ENABLE(gx3110vpu_reg->rPP_CTRL);
	else
		VPU_VPP_V_DOWNSCALE_DISABLE(gx3110vpu_reg->rPP_CTRL);

	if (HDownScaleEn == 1)
		VPU_VPP_H_DOWNSCALE_ENABLE(gx3110vpu_reg->rPP_CTRL);
	else
		VPU_VPP_H_DOWNSCALE_DISABLE(gx3110vpu_reg->rPP_CTRL);

	switch(PhaseMod)
	{
		case VPP_ZOOM_OUT:
			for(i = 0; i < 64; i++){
				VPU_VPP_SET_PHASE( gx3110vpu_reg->rPHASE,i,sPhaseZoomOut[i]);
			}
			break;
		case VPP_ZOOM_IN:
			for(i = 0; i < 64; i++){
				VPU_VPP_SET_PHASE( gx3110vpu_reg->rPHASE,i,sPhaseZoomIn[i]);
			}
			break;
		case VPP_ZOOM_NORMAL:
			for(i = 0; i < 64; i++){
				VPU_VPP_SET_PHASE( gx3110vpu_reg->rPHASE,i,sPhaseNomal[i]);
			}
			break;
		default:
			return -1;
	}

	switch(BufMod)
	{
		case 0x1001:
			VPU_VPP_BUFFER_PRI_LEVEL1(
					gx3110vpu_reg->rBUFF_CTRL1,
					gx3110vpu_reg->rBUFF_CTRL2);
			break;
		case 0x1002:
			VPU_VPP_BUFFER_PRI_LEVEL2(
					gx3110vpu_reg->rBUFF_CTRL1,
					gx3110vpu_reg->rBUFF_CTRL2);
			break;
		case 0x1003:
			VPU_VPP_BUFFER_PRI_LEVEL3(
					gx3110vpu_reg->rBUFF_CTRL1,
					gx3110vpu_reg->rBUFF_CTRL2);
			break;
		case 0x1004:
			VPU_VPP_BUFFER_PRI_LEVEL4(
					gx3110vpu_reg->rBUFF_CTRL1,
					gx3110vpu_reg->rBUFF_CTRL2);
			break;
		default:
			break;
	}

	return 0;
}

static void decode_over_isr(void)
{
	int scan_type, format;
	int aspect_ratio;
	int width, height;
	int frame_rate;
	GxAvRect clip_rect,view_rect;

	if (VIDEO_GET_READY_STATUS(videodec_0_reg)) {

		width        = VIDEO_GET_DECODEH_SIZE(videodec_0_reg);
		height       = VIDEO_GET_DECODEV_SIZE(videodec_0_reg);
		frame_rate   = VIDEO_GET_FRAME_RATE(videodec_0_reg);
		scan_type    = VIDEO_GET_PROGRESSIVE_SEQUENCE(videodec_0_reg);
		format       = VIDEO_GET_MPEG_FORMAT(videodec_0_reg);
		aspect_ratio = VIDEO_GET_ASPECT_RAITO(videodec_0_reg);

		*(volatile unsigned int *)(VIDEO_DEC_0_BASE_ADDR + 0x24) = (1 << 13);

		clip_rect.x      = 0;
		clip_rect.y      = 0;
		clip_rect.width  = width;
		clip_rect.height = height;

		view_rect.x = 0;
		view_rect.y = 0;
		view_rect.width  = sout_width;
		view_rect.height = sout_height;
		vpu_view_port(&clip_rect,&view_rect);
	}
}
static void sdc_config( unsigned int cap )
{
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_CAP) + (ESV_CHANNEL_ID << 2)) = cap;

	//*(volatile unsigned int *)(BUF0_ID + (ESV_CHANNEL_ID << 2)) = (ESV_CHANNEL_ID + 1);
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_ID) + (ESV_CHANNEL_ID << 2)) = (ESV_CHANNEL_ID + 1);

	//*(volatile unsigned int *)BUF_ENABLE	  |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_ENABLE) |= (1 << ESV_CHANNEL_ID);

	//*(volatile unsigned int *)BUF_COUNTER_CLR |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_COUNTER_CLR) |= (1 << ESV_CHANNEL_ID);

	//*(volatile unsigned int *)BUF_COUNTER_CLR &= ~(1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_COUNTER_CLR) &= ~(1 << ESV_CHANNEL_ID);

	//*(volatile unsigned int *)(BUF0_EMPTY_GATE + (ESV_CHANNEL_ID << 2)) = 512;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_EMPTY_GATE) + (ESV_CHANNEL_ID << 2)) = 512;

	//*(volatile unsigned int *)(BUF0_FULL_GATE + (ESV_CHANNEL_ID << 2)) = 60*1024;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_FULL_GATE) + (ESV_CHANNEL_ID << 2)) = 60*1024;

	//*(volatile unsigned int *)(BUF0_ALMOST_EMPTY_GATE + (ESV_CHANNEL_ID << 2)) = 10*1024;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_ALMOST_EMPTY_GATE) + (ESV_CHANNEL_ID << 2)) = 10*1024;

	//*(volatile unsigned int *)(BUF0_ALMOST_FULL_GATE + (ESV_CHANNEL_ID << 2)) = 1*1024;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_ALMOST_FULL_GATE) + (ESV_CHANNEL_ID << 2)) = 1*1024;

	//*(volatile unsigned int *)(BUF0_SKIP_FORBID_GATE + (ESV_CHANNEL_ID << 2)) = 512;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_SKIP_FORBID_GATE) + (ESV_CHANNEL_ID << 2)) = 512;

	//*(volatile unsigned int *)(BUF0_REPEAT_FORBID_GATE + (ESV_CHANNEL_ID << 2)) = 1024;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_REPEAT_FORBID_GATE) + (ESV_CHANNEL_ID << 2)) = 1024;

	//*(volatile unsigned int *)BUF_EMPTY_GATE_EN |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_EMPTY_GATE_EN) |= (1 << ESV_CHANNEL_ID);

	//*(volatile unsigned int *)BUF_FULL_GATE_EN |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_FULL_GATE_EN) |= (1 << ESV_CHANNEL_ID);

	//*(volatile unsigned int *)BUF_SKIP_FORBID_GATE_EN |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_SKIP_FORBID_GATE_EN) |= (1 << ESV_CHANNEL_ID);

	//*(volatile unsigned int *)BUF_REPEAT_FORBID_GATE_EN |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_REPEAT_FORBID_GATE_EN) |= (1 << ESV_CHANNEL_ID);
	//printf("sdc_config  end\n");
}

static void sdc_inc(unsigned int len)
{
	unsigned long val;

	while (len > 0)
	{
		unsigned int size = ((len > 0x7ff) ? 0x7ff : len);
		val = 0x01000000 | (((ESV_CHANNEL_ID + 1) << 16) & 0xff0000) | (size);
		//*(volatile unsigned int *)CPU_BUF_CONFIG = val;
		*(volatile unsigned int *)(REG_BASE_DRAM + CPU_BUF_CONFIG) = val;
		len -= size;
	}
}

static void sdc_reset(void)
{
	//*(volatile unsigned int *)(BUF0_ID + (ESV_CHANNEL_ID << 2)) = 0;
	*(volatile unsigned int *)((REG_BASE_DRAM + BUF0_ID) + (ESV_CHANNEL_ID << 2)) = 0;

	//*(volatile unsigned int *)BUF_ENABLE	  &= ~(1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_ENABLE) &= ~(1 << ESV_CHANNEL_ID);
	//*(volatile unsigned int *)BUF_COUNTER_CLR |= (1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_COUNTER_CLR) |= (1 << ESV_CHANNEL_ID);
	//*(volatile unsigned int *)BUF_COUNTER_CLR &= ~(1 << ESV_CHANNEL_ID);
	*(volatile unsigned int *)(REG_BASE_DRAM + BUF_COUNTER_CLR) &= ~(1 << ESV_CHANNEL_ID);
}



int find_tv_out_conf(unsigned char *data, VideoOutputInit *pConf, unsigned int size)
{
	int i = 0;

	while(size > 0)
	{
		if((data[i] == 0xff)
				&& (data[i+1] == 0xff)
				&& (data[i+2] == 0xff)
				&& (data[i+3] == 0xff)
				&& (data[i+4] == 0xff))
		{
			if(i == 0)
			{
				return -1;
			}
			else
			{
				memcpy(pConf, &data[i - sizeof(VideoOutputInit)], sizeof(VideoOutputInit));
				return 0;
			}
		}
		i    += sizeof(VideoOutputInit);
		size -= sizeof(VideoOutputInit);
	}

	if(size == 0)
	{
		return -1;
	}

	return 0;
}

void show_logo(unsigned char *esv, unsigned int size, unsigned int pts_insert)
{
	int ret = -1;
	unsigned char times = 0xff;
	unsigned int   len  = TV_OUT_CONFIG_SIZE;
	unsigned char *tvout_conf = NULL;

	struct partition_info *partition_v_set;
	struct partition_info *partition_logo;
	VideoOutputInit OutConfig = {0};

	tvout_conf = malloc(TV_OUT_CONFIG_SIZE);

	partition_v_set = partition_get(PARTITION_V_SET);
	partition_logo  = partition_get(PARTITION_LOGO);

	if(partition_v_set)
	{
		gxflash_readdata(partition_v_set->start_addr, tvout_conf, TV_OUT_CONFIG_SIZE);
	}
	else if(partition_logo)
	{
		gxflash_readdata(partition_logo->start_addr + partition_logo->total_size - TV_OUT_CONFIG_SIZE, tvout_conf, TV_OUT_CONFIG_SIZE);
	}
	else
		gxflash_readdata(TV_OUT_CONFIG_ADDR, tvout_conf, TV_OUT_CONFIG_SIZE);

	ret = find_tv_out_conf(tvout_conf, &OutConfig, len);

	if(ret == -1 ||
			OutConfig.VideoOutputInterface < VIDEO_OUTPUT_RCA ||
			OutConfig.VideoOutputInterface > VIDEO_OUTPUT_MAX ||
			OutConfig.VideoOutputMode      < VIDEO_OUTPUT_PAL ||
			OutConfig.VideoOutputMode      > VIDEO_OUTPUT_MODE_MAX)
	{
		//printf("not find user config,show logo with default\n'r");
		OutConfig.GPIOBit[0]           = 0xdf;
		OutConfig.GPIOBit[1]           = 0xdf;
		OutConfig.VideoOutputMode      = VIDEO_OUTPUT_PAL;
		OutConfig.VideoOutputInterface = VIDEO_OUTPUT_SCART_CVBS;
		//OutConfig.VideoOutputInterface = VIDEO_OUTPUT_SVIDEO_CVBS;
	}

	sdc_config(MPEG2_ESV_SIZE);

	vout_config(OutConfig);
	vpu_init();
	dec_init();
	dec_config(pts_insert,0);
	//dec_link_buffer((unsigned int)mpeg2_esv,MPEG2_ESV_SIZE);
	dec_link_buffer((unsigned int)esv, MPEG2_ESV_SIZE);
	dec_run();
	sdc_inc(size);
	slow_logo_inquire();

	while(times--)
	{
		if(VIDEO_GET_READY_STATUS(videodec_0_reg))
		{
			// video dec
			decode_over_isr();
		}

		if(VIDEO_GET_NEW_FRAME_STATUS(videodec_0_reg))
		{
			// video diplay
			display_isr();
			mdelay(50);
			dec_stop();//Speed up Startup
			mdelay(50);
			//*(volatile unsigned int*)0x1100100 = 0x30a030;//AntiFlicker
			break;
		}
	}
}

void hide_logo(void)
{
	dec_stop();
	sdc_reset();
	dec_cleanup();
	__raw_writel(0x10, REG_BASE_VPU + PP_CTRL);

}

