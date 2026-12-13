#include "stdio.h"
#include "string.h"

#include "util.h"
#include "gxhwlib_registers.h"
#include "io.h"
#include "config.h"
#include "common/types.h"

#include "gx_api.h"

#if 0
#define GX3200_LOGO_DBG(...)                printf( __VA_ARGS__)
#else
#define GX3200_LOGO_DBG(...)
#endif

#define TV_OUT_CONFIG_ADDR             (0x10000+0x200)
#define TV_OUT_CONFIG_SIZE             (0x800)

#define MPEG2_FIELD_SIZE                (304*1024) //MPEG2 场大小
#define MPEG2_FRAME_SIZE                (MPEG2_FIELD_SIZE * 2) //MPEG2 帧大小
#define MPEG2_ESV_SIZE                  (360*1024) //MPEG2 ESV大小

/* Exported Macros -------------------------------------------------------- */
#define CONFIG_BASE_ADDR                (0x0050A000)
#define VPU_REG_BASE_ADDR               (0x01100000)
#define TV_BASE_ADDR                    (0x01104000)

static u32 sout_width = 0;
static u32 sout_height = 0;

static u32 YUV420_bin = 0;
#define GX3200_ENCODING_MODE_CONFIG(data) \
{ \
	unsigned int reg_address = TV_BASE_ADDR; \
	unsigned int i = 0,j = 0;\
	for (i = 0,j = 0; i <= 0xdc; i += 4,j++) \
	*(volatile unsigned int *)(reg_address + i) = data[j];\
}

static unsigned int gx3200_dve_ypbpr_720p_60hz[] = {
	0x0005002D, 0x00000000, 0x0097D405, 0x00100600,
	0x00781E13, 0x00B0A610, 0x25D05940, 0x1EC39102,
	0x20885218, 0x2010F094, 0x00050000, 0x00000000,
	0x6B953F3F, 0x01803F37, 0x00000000, 0x0000009d,
	0x00000000, 0x00000000, 0x0000009d, 0x00000000,
	0x00002012, 0x0012C4B0, 0x0081FB16, 0x06400000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0xaaaaaaaa, 0x000000A9,
	0x00000000, 0x0001FFFE, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x002E8338, 0x00002093,
	0x02850671, 0x00001096, 0x020000a4, 0x00025625,
	0x00004AC4, 0x0000C2E7, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x10002083, 0x40866082,
	0xA000B083, 0xD081F086, 0x10040100, 0x00000000
};

static u32 vout_config_data(void)
{
	/*****************************the config of the data*****************/
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x60)  |= (1 << 29);
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0xa0)  |= (1 << 12);
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0xa0)  &= ~(1 << 12);

	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x0c)   = (sout_width >> 1);
	//*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x0c)  = (sout_width );
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x0c)  |= (((sout_height>>1)-2) << 16);
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x14)  &= ~(0x3ff);
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x14)  |= (sout_width >> 1);
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x9c)   = sout_width;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x51c)  = 2;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x500)  = YUV420_bin;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x504)  = YUV420_bin + sout_width;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x508)  = YUV420_bin + (sout_width*sout_height);
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x50c)  = YUV420_bin + (sout_width*sout_height) + sout_width;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x060) |= 1<<19;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x100)  = 0x00ff0000;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x200)  = 0x00ff0000;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x060) |= 1<<20;

	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x06c)  = ~0;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x070)  = ~0;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x074)  = ~0;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x078)  = ~0;
	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x07c)  = ~0;

	*(volatile u32 *)(VPU_REG_BASE_ADDR + 0x000) |= 1;


	return 0 ;
}

static u32 vout_config_output(void)
{


	*(volatile u32 *)(TV_BASE_ADDR     + 0x00)   = 0x10000;
	*(volatile u32 *)(CONFIG_BASE_ADDR + 0x1c)  |= 1<<23;
	*(volatile u32 *)(CONFIG_BASE_ADDR + 0x20)  |= 1<<23;
	*(volatile u32 *)(CONFIG_BASE_ADDR + 0x24)  |= 1<<7;//576p Mode

	*(volatile u32 *)(CONFIG_BASE_ADDR + 0x134) |= 2<<26;
	*(volatile u32 *)(CONFIG_BASE_ADDR + 0x134) |= 2<<29;
	//*(volatile u32 *)0x050a138 |= 3<<11;
	//*(volatile u32 *)0x050a138 |= 1;
	*(volatile u32 *)(CONFIG_BASE_ADDR + 0x138)  = 0x02029a80;

#if 0
	//297M
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0xC8) = ( 0<<15 ) | ( 0<<13 ) | ( 4 << 8) | 54;
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0xC8) = ( 1<<15 ) | ( 0<<13 ) | ( 4 << 8) | 54;

	//sys_clk   74.25MHZ	4分频
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0x24) |= ((2<<2) | (1<<1));//4 divide frequency
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0x24) &= ~(1<<1);
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0x24) |= (1<<1);
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0x24) &= ~(1<<7);//HDMI mode
	*(volatile unsigned int*)(CONFIG_BASE_ADDR + 0x170) |= (1<<12);//normal mode



	GX3200_ENCODING_MODE_CONFIG(gx3200_dve_ypbpr_720p_60hz);

#endif
	//the data of the input choice, if 0xdc, it means the color region

	*(volatile u32 *)(TV_BASE_ADDR     + 0xa8) = 0x2c;
	//*(volatile u32 *)(TV_BASE_ADDR     + 0xa8) = 0xac;
	*(volatile u32 *)(TV_BASE_ADDR     + 0x34) = 0x3f37;

	return 0;
}

void platform_show_logo(unsigned char *logo_buf, unsigned int logo_size, enum cvbs_mode_enum cvbs_mode, enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode)
{
	YUV420_bin = (u32 )logo_buf;
	sout_width                = 720;
	sout_height               = 576;
	//sout_width                = 1280;
	//sout_height               = 720 ;
	if(vout_config_data())
		GX3200_LOGO_DBG("\r\nvout config error\r\n");

	if(vout_config_output())
		GX3200_LOGO_DBG("\r\nvout config error\r\n");
}

void hide_logo(void)
{

}

