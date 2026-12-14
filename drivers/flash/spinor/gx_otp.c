#include "gx3201_api.h"

extern int gx_reg_read(unsigned int addr, unsigned int mask);
extern void gx_reg_write(unsigned int addr, unsigned int val, unsigned int mask);
extern void gx_timer_delay_us(unsigned int us);

int gx_otp_read(unsigned int addr, int len, unsigned char *buf)
{
	int i;
	unsigned int a, base, off, mm;

	gx_reg_write(0xa0f80004, gx_reg_read(0xa0f80004, 0xffff) | 0x1, 0xffff);
	while (!(gx_reg_read(0xa0f80008, 0xffff) & (1 << 10)))
		;

	for (i = 0; i < len; i++, buf++) {
		a = (addr + i) & 0x7ff;
		mm = 1;
		if (a >= 0x148 && a <= 0x14f) {
			base = 0xa030a560;
			off = 0x148;
		} else if (a >= 0x150 && a <= 0x15b) {
			base = 0xa030a190;
			off = 0x150;
		} else if (a == 0) {
			base = 0xa030a574;
			off = 0;
		} else {
			mm = 0;
		}
		if (mm) {
			a -= off;
			*buf = *(unsigned int *)(base + (a & ~3)) >> ((a & 3) * 8);
		} else {
			a <<= 3;
			while (gx_reg_read(0xa0f80008, 0xffff) & (1 << 8))
				;
			gx_reg_write(0xa0f80000, a | (1 << 14), 0xffff);
			gx_timer_delay_us(64);
			gx_reg_write(0xa0f80000, gx_reg_read(0xa0f80000, 0xffff) & ~(1 << 14), 0xffff);
			while (!(gx_reg_read(0xa0f80008, 0xffff) & (1 << 9)))
				;
			*buf = gx_reg_read(0xa0f80008, 0xffff);
			gx_reg_write(0xa0f80000, 0, 0xffff);
		}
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
		gx_timer_delay_us(64);
		gx_reg_write(0xa0f80000, v, 0xffff);
		gx_timer_delay_us(64);
	}

	v = *(volatile unsigned int *)0xa030a13c;
	v &= ~(1 << 20);
	v |= otp_save_13c << 20;
	*(volatile unsigned int *)0xa030a13c = v;
	v = *(volatile unsigned int *)0xa030a140;
	v &= ~(1 << 11);
	v |= otp_save_140 << 11;
	*(volatile unsigned int *)0xa030a140 = v;

	gx_reg_write(0xa0f80000, 0, 0xffff);

	return len;
}
