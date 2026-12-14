#include "gx3201_api.h"

extern int gx_reg_read(unsigned int addr, unsigned int mask);
extern void gx_reg_write(unsigned int addr, unsigned int val, unsigned int mask);

int gx_otp_read(unsigned int addr, int len, unsigned char *buf)
{
	int i;
	unsigned int a, off, base;

	gx_reg_write(0xa0f80004, gx_reg_read(0xa0f80004, 0xffff) | 0x1, 0xffff);
	while (!(gx_reg_read(0xa0f80008, 0xffff) & (1 << 10)))
		;

	for (i = 0; i < len; i++, buf++) {
		a = (addr + i) & 0x7ff;
		if (a >= 0x148 && a <= 0x14f) {
			off = 0x148;
			base = 0xa030a560;
		} else if (a >= 0x150 && a <= 0x15b) {
			off = 0x150;
			base = 0xa030a190;
		} else if (a == 0) {
			off = 0;
			base = 0xa030a574;
		} else {
			a <<= 3;
			while (gx_reg_read(0xa0f80008, 0xffff) & (1 << 8))
				;
			gx_reg_write(0xa0f80000, a | (1 << 14), 0xffff);
			udelay(64);
			gx_reg_write(0xa0f80000, gx_reg_read(0xa0f80000, 0xffff) & ~(1 << 14), 0xffff);
			while (!(gx_reg_read(0xa0f80008, 0xffff) & (1 << 9)))
				;
			*buf = gx_reg_read(0xa0f80008, 0xffff);
			gx_reg_write(0xa0f80000, 0, 0xffff);
			continue;
		}
		a -= off;
		*buf = *(volatile unsigned int *)(base + (a & ~3)) >> ((a & 3) * 8);
	}

	gx_reg_write(0xa0f80000, 0, 0xffff);

	return len;
}

static unsigned char otp_save_13c;
static unsigned char otp_save_140;

int gx_otp_write(unsigned int addr, int len, unsigned char *buf)
{
	int i;
	unsigned int v;

	gx_reg_write(0xa0f80004, gx_reg_read(0xa0f80004, 0xffff) | 0x1, 0xffff);

	otp_save_13c = (*(volatile unsigned int *)0xa030a13c >> 20) & 1;
	otp_save_140 = (*(volatile unsigned int *)0xa030a140 >> 11) & 1;
	*(volatile unsigned int *)0xa030a13c &= ~(1 << 20);
	*(volatile unsigned int *)0xa030a140 |= 1 << 11;

	while (!(gx_reg_read(0xa0f80008, 0xffff) & (1 << 10)))
		;

	for (i = 0; i < len; i++) {
		v = (((addr + i) & 0x7ff) << 3) | (buf[i] << 16);
		while (gx_reg_read(0xa0f80008, 0xffff) & (1 << 8))
			;
		gx_reg_write(0xa0f80000, v | (1 << 15), 0xffff);
		udelay(64);
		gx_reg_write(0xa0f80000, v, 0xffff);
		udelay(64);
	}

	*(volatile unsigned int *)0xa030a13c = (*(volatile unsigned int *)0xa030a13c & ~(1 << 20)) | (otp_save_13c << 20);
	*(volatile unsigned int *)0xa030a140 = (*(volatile unsigned int *)0xa030a140 & ~(1 << 11)) | (otp_save_140 << 11);

	gx_reg_write(0xa0f80000, 0, 0xffff);

	return len;
}
