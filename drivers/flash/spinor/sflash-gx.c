/*
 * =====================================================================================
 *
 *       Filename:  sflash-gx.c
 *
 *    Description:
 *       Compiler:  gcc
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *	Release History
 *  Version				Date				Author				Description
 *	  1.0			   20120515				huangjb			   lots of modify
 * =====================================================================================
 */

#include "stdio.h"

#include "io.h"
#include "util.h"
#include "config.h"
#include "gx_api.h"
#include "gxhwlib_registers.h"

#include "flash.h"
#include "sflash.h"
#include "string.h"


#ifdef CONFIG_ENABLE_FULLFUNCTION

/*
 *En25qXX spi Flash, Eon Silicon Solution Inc. www.eonssi.com
 *Note;there is no bit TB, so bp3 insteadly
 * bp3: 0 bottom mode  1 top mode different from others
 */

struct gxspi_range en25f16_ranges[] = {
	/*
	 * En25f16-100HIP datasheet 2M byte,company is EON; { otp, wpdis, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,   24 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,   28 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,   30 * 0x10000} },
	{ 0, 0, 0x1, {0x000000,   31 * 0x10000} },
	//{ X, X, 0x7, {0x000000, 2048 * 1024} },
};

struct gxspi_range en25q16_ranges[] = {
	/*
	 * En25q16 datasheet 2M byte,company is EON; { otp, wpdis, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,   24 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,   28 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,   30 * 0x10000} },
	{ 0, 0, 0x1, {0x000000,   31 * 0x10000} },
	//{ X, X, 0x7, {0x000000, 2048 * 1024} },
};

struct gxspi_range en25qh16_ranges[] = {
	/*
	 * En25qh16-104HIP datasheet 2M byte,company is EON; { otp, wpdis, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   16 * 0x10000} },
	//{ X, X, 0x7, {0x000000, 2048 * 1024} },
};

struct gxspi_range en25f32_ranges[] = {
	/*
	 * En25f32  datasheet 4M byte,company is EON; { otp, wpdis, bp3, bp[2:0], {0, 0} }
	 */
	// { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x6, {0x000000,   32 * 0x10000} },
	{ 0, 0, 0x5, {0x000000,   48 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,   56 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,   60 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,   62 * 0x10000} },
	{ 0, 0, 0x1, {0x000000,   63 * 0x10000} },

	{ 0, 1, 0x6, {0x3FFFFF,   32 * 0x10000} },
	{ 0, 1, 0x5, {0x3FFFFF,   48 * 0x10000} },
	{ 0, 1, 0x4, {0x3FFFFF,   56 * 0x10000} },
	{ 0, 1, 0x3, {0x3FFFFF,   60 * 0x10000} },
	{ 0, 1, 0x2, {0x3FFFFF,   62 * 0x10000} },
	{ 0, 1, 0x1, {0x3FFFFF,   63 * 0x10000} },
	//{ 0, 1, 0x7, {0x3FFFFF, 64 * 0x10000} },
};

struct gxspi_range en25q32_ranges[] = {
	/*
	 * En25q32b datasheet 4M byte,company is EON; { otp, wpdis, bp3, bp[2:0], {0, 0} }
	 */
	// { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x6, {0x000000,   32 * 0x10000} },
	{ 0, 0, 0x5, {0x000000,   48 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,   56 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,   60 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,   62 * 0x10000} },
	{ 0, 0, 0x1, {0x000000,   63 * 0x10000} },

	{ 0, 1, 0x6, {0x3FFFFF,   32 * 0x10000} },
	{ 0, 1, 0x5, {0x3FFFFF,   48 * 0x10000} },
	{ 0, 1, 0x4, {0x3FFFFF,   56 * 0x10000} },
	{ 0, 1, 0x3, {0x3FFFFF,   60 * 0x10000} },
	{ 0, 1, 0x2, {0x3FFFFF,   62 * 0x10000} },
	{ 0, 1, 0x1, {0x3FFFFF,   63 * 0x10000} },
	//{ 0, 1, 0x7, {0x3FFFFF, 64 * 0x10000} },
};

struct gxspi_range en25q64_ranges[] = {
	/*
	 * En25q64 datasheet 8M byte,company is EON; { otp, wpdis, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x6, {0x000000,   96 * 0x10000} },
	{ 0, 0, 0x5, {0x000000,  112 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,  120 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,  124 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,  126 * 0x10000} },
	{ 0, 0, 0x1, {0x000000,  127 * 0x10000} },

	{ 0, 1, 0x6, {0x7FFFFF,   96 * 0x10000} },
	{ 0, 1, 0x5, {0x7FFFFF,  112 * 0x10000} },
	{ 0, 1, 0x4, {0x7FFFFF,  120 * 0x10000} },
	{ 0, 1, 0x3, {0x7FFFFF,  124 * 0x10000} },
	{ 0, 1, 0x2, {0x7FFFFF,  126 * 0x10000} },
	{ 0, 1, 0x1, {0x7FFFFF,  127 * 0x10000} },
	//{ 0, 1, 0x7, {0x7FFFFF, 128 * 0x10000} },
};

struct gxspi_range en25q128_ranges[] = {
	/*
	 * En25q128_d datasheet 16M byte,company is EON; { otp, wpdis, bp3, bp[2:0], {0, 0} }
	 */
	//    { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x6, {0x000000,   224 * 0x10000} },
	{ 0, 0, 0x5, {0x000000,   240 * 0x10000} },
	{ 0, 0, 0x4, {0x000000,   248 * 0x10000} },
	{ 0, 0, 0x3, {0x000000,   252 * 0x10000} },
	{ 0, 0, 0x2, {0x000000,   254 * 0x10000} },
	{ 0, 0, 0x1, {0x000000,   255 * 0x10000} },

	{ 0, 1, 0x6, {0xFFFFFF,   224 * 0x10000} },
	{ 0, 1, 0x5, {0xFFFFFF,   240 * 0x10000} },
	{ 0, 1, 0x4, {0xFFFFFF,   248 * 0x10000} },
	{ 0, 1, 0x3, {0xFFFFFF,   252 * 0x10000} },
	{ 0, 1, 0x2, {0xFFFFFF,   254 * 0x10000} },
	{ 0, 1, 0x1, {0xFFFFFF,   255 * 0x10000} },
	//{ 0, 1, 0x7, {0xFFFFFF, 256 * 0x10000} },
};

/*
 *F25lXX spi Flash, Elite Semiconductor Memory Technology Inc.
 *0 top 1 bottom for ESMI Spi Flash
 */
static struct gxspi_range f25l016_ranges[] = {
	/*
	 * f25l16pa datasheet 2M byte,company is ESMT; { reserved, bp3, bp[2:0], {0, 0} }
	 */
	//  { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x1FFFFF,   1  * 0x10000} },
	{ 0, 0, 0x2, {0x1FFFFF,   2  * 0x10000} },
	{ 0, 0, 0x3, {0x1FFFFF,   4  * 0x10000} },
	{ 0, 0, 0x4, {0x1FFFFF,   8  * 0x10000} },
	{ 0, 0, 0x5, {0x1FFFFF,  16  * 0x10000} },
	{ 0, 1, 0x2, {0x000000,  16  * 0x10000} },
	{ 0, 1, 0x3, {0x000000,  24  * 0x10000} },
	{ 0, 1, 0x4, {0x000000,  28  * 0x10000} },
	{ 0, 1, 0x5, {0x000000,  30  * 0x10000} },
	{ 0, 1, 0x6, {0x000000,  31  * 0x10000} },
	//{ 0, 0, 0x6, {0x1FFFFF,  32  * 0x10000} },
	//{ 0, 0, 0x7, {0x1FFFFF,  32  * 0x10000} },
};

static struct gxspi_range f25l032_ranges[] = {
	/*
	 * F25L032QA datasheet 4M byte,company is ESMT; { reserved, bp3, bp[2:0], {0, 0} }
	 */
	// { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x3FFFFF,   1  * 0x10000} },
	{ 0, 0, 0x2, {0x3FFFFF,   2  * 0x10000} },
	{ 0, 0, 0x3, {0x3FFFFF,   4  * 0x10000} },
	{ 0, 0, 0x4, {0x3FFFFF,   8  * 0x10000} },
	{ 0, 0, 0x5, {0x3FFFFF,  16  * 0x10000} },
	{ 0, 0, 0x6, {0x3FFFFF,  32  * 0x10000} },
	{ 0, 1, 0x1, {0x000000,  32  * 0x10000} },
	{ 0, 1, 0x2, {0x000000,  48  * 0x10000} },
	{ 0, 1, 0x3, {0x000000,  56  * 0x10000} },
	{ 0, 1, 0x4, {0x000000,  60  * 0x10000} },
	{ 0, 1, 0x5, {0x000000,  62  * 0x10000} },
	{ 0, 1, 0x6, {0x000000,  63  * 0x10000} },
	//{ 0, 1, 0x7, {0x3FFFFF,  64  * 0x10000} },
};

/*
 *GD25XX spi Flash, Elite Semiconductor Memory Technology Inc.
 */
struct gxspi_range gd25q16_ranges[] = {
	/*
	 * GD25q16 datasheet 2M byte,company is Gigadevice; { bp4, bp3, bp[2:0], {0, 0} }
	 */
	// { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x1FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x1FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x1FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x1FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x1FFFFF,   16 * 0x10000} },
	{ 0, 1, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   16 * 0x10000} },
	//{ 0, 1, 0x6, {0x000000,   32 * 0x10000} },
};

struct gxspi_range gd25q32_ranges[] = {
	/*
	 * GD25q32 datasheet 4M byte,company is Gigadevice; { bp4, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0x0, {0x3FFFFF,    0 * 1024} },/* none */
	{ 0, 0, 0x1, {0x3FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x3FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x3FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x3FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x3FFFFF,   16 * 0x10000} },
	{ 0, 0, 0x6, {0x3FFFFF,   32 * 0x10000} },

	{ 0, 1, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,   32 * 0x10000} },
	//{ 0, 1, 0x7, {0x000000,   64 * 0x10000} },
};

struct gxspi_range gd25q64_ranges[] = {
	/*
	 * GD25q64  datasheet 8M byte,company is Gigadevice; { bp4, bp3, bp[2:0], {0, 0} }
	 */
	//CMP = 0 for default, ignore CMP = 1
	//    { 0, 0, 0x0, {0x7FFFFF,    0 * 1024} },
	{ 0, 0, 0x1, {0x7FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x2, {0x7FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x3, {0x7FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x4, {0x7FFFFF,   16 * 0x10000} },
	{ 0, 0, 0x5, {0x7FFFFF,   32 * 0x10000} },
	{ 0, 0, 0x6, {0x7FFFFF,   64 * 0x10000} },

	{ 0, 1, 0x1, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   32 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,   64 * 0x10000} },
	//{ 0, 1, 0x7, {0x000000,  128 * 0x10000} },/* none */
};

/*
 *M25PXX spi Flash, Micron(Numonyx)
 */

struct gxspi_range m25p016_ranges[] = {
	/*
	 * M25P016  datasheet 2M byte,company is Micron; {   0,  0, bp[2:0], {0, 0} }
	 */
	//  { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x1FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x1FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x1FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x1FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x1FFFFF,   16 * 0x10000} },
	//{ 0, 0, 0x7, {0x1FFFFF, 32 * 0x10000} },
};

struct gxspi_range n25q032_ranges[] = {
	/*
	 * N25Q032  datasheet 4M byte,company is Micron; { sec, tb, bp[2:0], {0, 0} }
	 */
	//  { 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x3FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x3FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x3FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x3FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x3FFFFF,   16 * 0x10000} },
	{ 0, 0, 0x6, {0x3FFFFF,   32 * 0x10000} },
	//{ 0, 0, 0x7, {0x3FFFFF, 4096 * 1024} },
	{ 0, 1, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,   32 * 0x10000} },
	//{ 0, 1, 0x7, {0x000000, 4096 * 1024} },
};

struct gxspi_range n25q064_ranges[] = {
	/*
	 * N25q064  datasheet 8M byte,company is Micron; { tb, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x7FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x7FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x7FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x7FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x7FFFFF,   16 * 0x10000} },
	{ 0, 0, 0x6, {0x7FFFFF,   32 * 0x10000} },
	{ 0, 0, 0x7, {0x7FFFFF,   64 * 0x10000} },
	//{ 1, 0, 0x0, {0x7FFFFF, 8192 * 1024} },

	{ 0, 1, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,   32 * 0x10000} },
	{ 0, 1, 0x7, {0x000000,   64 * 0x10000} },
	//{ 1, 1, 0x0, {0x000000, 8192 * 1024} },
};

struct gxspi_range m25p128_ranges[] = {
	/*
	 * M25P128 datasheet 16M byte,company is Micron; { sec, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x7FFFFF,    1 * 4 * 0x10000} },
	{ 0, 0, 0x2, {0x7FFFFF,    2 * 4 * 0x10000} },
	{ 0, 0, 0x3, {0x7FFFFF,    4 * 4 * 0x10000} },
	{ 0, 0, 0x4, {0x7FFFFF,    8 * 4 * 0x10000} },
	{ 0, 0, 0x5, {0x7FFFFF,   16 * 4 * 0x10000} },
	{ 0, 0, 0x6, {0x7FFFFF,   32 * 4 * 0x10000} },
	//{ 0, 0, 0x7, {0x7FFFFF, 4096 * 4 * 1024} },
};

struct gxspi_range n25q128_ranges[] = {
	/*
	 * N25Q128  datasheet 16M byte,company is Micron; { tb, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0xFFFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0xFFFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0xFFFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0xFFFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0xFFFFFF,   16 * 0x10000} },
	{ 0, 0, 0x6, {0xFFFFFF,   32 * 0x10000} },
	{ 0, 0, 0x7, {0xFFFFFF,   64 * 0x10000} },
	{ 1, 0, 0x0, {0xFFFFFF,  128 * 0x10000} },
	//{ 1, 0, 0x1, {0xFFFFFF, 8192 * 2 * 1024} },

	{ 0, 1, 0x1, {0x000000,    1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,    2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,    4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,    8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,   32 * 0x10000} },
	{ 0, 1, 0x7, {0x000000,   64 * 0x10000} },
	{ 1, 1, 0x0, {0x000000,  128 * 0x10000} },
	//{ 1, 1, 0x1, {0x000000, 8192 * 2 * 1024} },
};

/*
 *MX25LXX spi Flash
 */

struct gxspi_range mx25l16_ranges[] = {
	/*
	 * MX25L1606E  datasheet 2M byte,company is MXIC; { tb, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x1FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x1FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x1FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x1FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x1FFFFF,   16 * 0x10000} },

	{ 0, 1, 0x2, {0x000000,   16 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,   24 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,   28 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   30 * 0x10000} },
	//{ 0, 1, 0x6, {0x000000, 2048 * 1024} },
};

struct gxspi_range mx25l32_ranges[] = {
	/*
	 * MX25L3206E  datasheet 4M byte,company is MXIC; { tb, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x3FFFFF,    1 * 0x10000} },
	{ 0, 0, 0x2, {0x3FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x3, {0x3FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x4, {0x3FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x5, {0x3FFFFF,   16 * 0x10000} },
	{ 0, 0, 0x6, {0x3FFFFF,   32 * 0x10000} },

	{ 0, 1, 0x1, {0x000000,   32 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,   48 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,   56 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,   60 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,   62 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,   63 * 0x10000} },
	//{ 0, 1, 0x7, {0x000000, 4096 * 1024} },
};

struct gxspi_range mx25l64_ranges[] = {
	/*
	 * Mx25L6406E datasheet 8M byte,company is MXIC; { tb, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x7FFFFF,    2 * 0x10000} },
	{ 0, 0, 0x2, {0x7FFFFF,    4 * 0x10000} },
	{ 0, 0, 0x3, {0x7FFFFF,    8 * 0x10000} },
	{ 0, 0, 0x4, {0x7FFFFF,   16 * 0x10000} },
	{ 0, 0, 0x5, {0x7FFFFF,   32 * 0x10000} },
	{ 0, 0, 0x6, {0x7FFFFF,   64 * 0x10000} },
	{ 0, 1, 0x1, {0x000000,   64 * 0x10000} },
	{ 0, 1, 0x2, {0x000000,   96 * 0x10000} },
	{ 0, 1, 0x3, {0x000000,  112 * 0x10000} },
	{ 0, 1, 0x4, {0x000000,  120 * 0x10000} },
	{ 0, 1, 0x5, {0x000000,  124 * 0x10000} },
	{ 0, 1, 0x6, {0x000000,  126 * 0x10000} },
	//{ 0, 0, 0x7, {0x7FFFFF, 8192 * 1024} },
};

struct gxspi_range mx25l128_ranges[] = {
	/*
	 * Mx25L12835E datasheet 16M byte,company is MXIC; { tb, bp3, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0xFFFFFF,  2  * 0x10000} },
	{ 0, 0, 0x2, {0xFFFFFF,  4  * 0x10000} },
	{ 0, 0, 0x3, {0xFFFFFF,  8  * 0x10000} },
	{ 0, 0, 0x4, {0xFFFFFF,  16 * 0x10000} },
	{ 0, 0, 0x5, {0xFFFFFF,  32 * 0x10000} },
	{ 0, 0, 0x6, {0xFFFFFF,  64 * 0x10000} },
	{ 0, 0, 0x7, {0xFFFFFF, 128 * 0x10000} },
	//{ 1, 0, 0x0, {0xFFFFFF, 8192 * 1024} },
};

/*
 *S25FLXX spi Flash, Spansion
 *Note: bit Sec TB in Configuration Register
 */
//static struct gxspi_range s25fl016_ranges[] = {//S25FL016K  datasheet 2M byte,company is Spasion; { sec, tb, bp[2:0], {0, 0} }  //mayb add
//	//{ 0, 0, 0, {0, 0} },    /* none */
//	{ 0, 0, 0x1, {0x1FFFFF, 1 * 0x10000} },
//	{ 0, 0, 0x2, {0x1FFFFF, 2 * 0x10000} },
//	{ 0, 0, 0x3, {0x1FFFFF, 4 * 0x10000} },
//	{ 0, 0, 0x4, {0x1FFFFF, 8 * 0x10000} },
//	{ 0, 0, 0x5, {0x1FFFFF, 16* 0x10000} },
//
//	{ 0, 1, 0x1, {0x000000, 1 * 0x10000} },
//	{ 0, 1, 0x2, {0x000000, 2 * 0x10000} },
//	{ 0, 1, 0x3, {0x000000, 4 * 0x10000} },
//	{ 0, 1, 0x4, {0x000000, 8 * 0x10000} },
//	{ 0, 1, 0x5, {0x000000, 16* 0x10000} },
//	//{ X, 1, 0x6, {0x000000, 64 * 32* 1024} },
//};
//
#if 1

static struct gxspi_range s25fl032_ranges[] = {//S25FL032K  datasheet 4M byte,company is Spasion; { sec, tb, bp[2:0], {0, 0} }  //mayb add
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x3FFFFF, 1 * 0x10000} },
	{ 0, 0, 0x2, {0x3FFFFF, 2 * 0x10000} },
	{ 0, 0, 0x3, {0x3FFFFF, 4 * 0x10000} },
	{ 0, 0, 0x4, {0x3FFFFF, 8 * 0x10000} },
	{ 0, 0, 0x5, {0x3FFFFF, 16* 0x10000} },
	{ 0, 0, 0x6, {0x3FFFFF, 32* 0x10000} },

	{ 0, 1, 0x1, {0x000000, 1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000, 2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000, 4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000, 8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000, 16* 0x10000} },
	{ 0, 1, 0x6, {0x000000, 32* 0x10000} },
	//{ X, 1, 0x7, {0x000000, 64 * 64* 1024} },
};


static struct gxspi_range s25fl064_ranges[] = {
	/*
	 * S25FL064P  datasheet 8M byte,company is Spasion; { sec, tb, bp[2:0], {0, 0} }
	 * in fact, bit tp is replaced in config register(bit tbprot 0 mode_top 1 mode_bottom)
	 * status reg [SRWD P_ERR E_ERR BP2 BP1 BP0 WEL WIP]
	 * config reg [NA  NA TBPROT NA BPNV TBPARM QUAD FREEZE]
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x7FFFFF, 2 * 1 * 0x10000} },
	{ 0, 0, 0x2, {0x7FFFFF, 2 * 2 * 0x10000} },
	{ 0, 0, 0x3, {0x7FFFFF, 2 * 4 * 0x10000} },
	{ 0, 0, 0x4, {0x7FFFFF, 2 * 8 * 0x10000} },
	{ 0, 0, 0x5, {0x7FFFFF, 2 * 16* 0x10000} },
	{ 0, 0, 0x6, {0x7FFFFF, 2 * 32* 0x10000} },
	//{ 0, 0, 0x7, {0x7FFFFF, 2 * 64* 0x10000} },

};

static struct gxspi_range s25fl128_ranges[] = {
	/*
	 * S25FL129P  datasheet 16M byte,company is Spasion; { sec, tb, bp[2:0], {0, 0} }
	 * in fact, bit tp is replaced in config register(bit tbprot 0 mode_top 1 mode_bottom)
	 * status reg [SRWD P_ERR E_ERR BP2 BP1 BP0 WEL WIP]
	 * config reg [NA  NA TBPROT NA BPNV TBPARM QUAD FREEZE]
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x00000, 4 * 1 * 0x10000} },
	{ 0, 0, 0x2, {0x00000, 4 * 2 * 0x10000} },
	{ 0, 0, 0x3, {0x00000, 4 * 4 * 0x10000} },
	{ 0, 0, 0x4, {0x00000, 4 * 8 * 0x10000} },
	{ 0, 0, 0x5, {0x00000, 4 * 16* 0x10000} },
	{ 0, 0, 0x6, {0x00000, 4 * 32* 0x10000} },
	//{ 0, 0, 0x7, {0xFFFFFF,  4 * 64* 0x10000} },
};
#endif
/*
 *W25QXX spi Flash, Winbond
 *default CMP = 0, which is the default value for Winbond Spi Flash
 */

static struct gxspi_range w25q16_ranges[] = {
	/*
	 * W25Q16BV   datasheet 2M byte,company is Winbond; { sec, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x1FFFFF, 1 * 0x10000} },
	{ 0, 0, 0x2, {0x1FFFFF, 2 * 0x10000} },
	{ 0, 0, 0x3, {0x1FFFFF, 4 * 0x10000} },
	{ 0, 0, 0x4, {0x1FFFFF, 8 * 0x10000} },
	{ 0, 0, 0x5, {0x1FFFFF, 16* 0x10000} },

	{ 0, 1, 0x1, {0x000000, 1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000, 2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000, 4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000, 8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000, 16* 0x10000} },
	//{ 0, 1, 0x6, {0x000000, 32* 0x10000} },
};

static struct gxspi_range w25q32_ranges[] = {
	/*
	 * W25Q32BV   datasheet 4M byte,company is Winbond; { sec, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x3FFFFF, 1 * 0x10000} },
	{ 0, 0, 0x2, {0x3FFFFF, 2 * 0x10000} },
	{ 0, 0, 0x3, {0x3FFFFF, 4 * 0x10000} },
	{ 0, 0, 0x4, {0x3FFFFF, 8 * 0x10000} },
	{ 0, 0, 0x5, {0x3FFFFF, 16* 0x10000} },
	{ 0, 0, 0x6, {0x3FFFFF, 32* 0x10000} },

	{ 0, 1, 0x1, {0x000000, 1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000, 2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000, 4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000, 8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000, 16* 0x10000} },
	{ 0, 1, 0x6, {0x000000, 32* 0x10000} },
	//{ 0, 1, 0x7, {0x000000, 64* 0x10000} },
};

static struct gxspi_range w25q64_ranges[] = {
	/*
	 * W25Q64CV   datasheet 8M byte,company is Winbond; { sec, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0x7FFFFF, 2 * 1 * 0x10000} },
	{ 0, 0, 0x2, {0x7FFFFF, 2 * 2 * 0x10000} },
	{ 0, 0, 0x3, {0x7FFFFF, 2 * 4 * 0x10000} },
	{ 0, 0, 0x4, {0x7FFFFF, 2 * 8 * 0x10000} },
	{ 0, 0, 0x5, {0x7FFFFF, 2 * 16* 0x10000} },
	{ 0, 0, 0x6, {0x7FFFFF, 2 * 32* 0x10000} },

	{ 0, 1, 0x1, {0x000000, 2 * 1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000, 2 * 2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000, 2 * 4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000, 2 * 8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000, 2 * 16* 0x10000} },
	{ 0, 1, 0x6, {0x000000, 2 * 32* 0x10000} },
	//{ X, 1, 0x7, {0x000000, 2 * 64* 0x10000} },
};

static struct gxspi_range w25q128_ranges[] = {
	/*
	 * W25Q128BV  datasheet 16M byte,company is Winbond; { sec, tb, bp[2:0], {0, 0} }
	 */
	//{ 0, 0, 0, {0, 0} },    /* none */
	{ 0, 0, 0x1, {0xFFFFFF, 4 * 1 * 0x10000} },
	{ 0, 0, 0x2, {0xFFFFFF, 4 * 2 * 0x10000} },
	{ 0, 0, 0x3, {0xFFFFFF, 4 * 4 * 0x10000} },
	{ 0, 0, 0x4, {0xFFFFFF, 4 * 8 * 0x10000} },
	{ 0, 0, 0x5, {0xFFFFFF, 4 * 16* 0x10000} },
	{ 0, 0, 0x6, {0xFFFFFF, 4 * 32* 0x10000} },

	{ 0, 1, 0x1, {0x000000, 4 * 1 * 0x10000} },
	{ 0, 1, 0x2, {0x000000, 4 * 2 * 0x10000} },
	{ 0, 1, 0x3, {0x000000, 4 * 4 * 0x10000} },
	{ 0, 1, 0x4, {0x000000, 4 * 8 * 0x10000} },
	{ 0, 1, 0x5, {0x000000, 4 * 16* 0x10000} },
	{ 0, 1, 0x6, {0x000000, 4 * 32* 0x10000} },
	//{ X, 1, 0x7, {0x000000, 64 * 4 * 64* 1024} },
};
#   define WRITE_PROTECT_TABLE(x)  \
	.prange = x ## _ranges,  \
.count  = sizeof(x ## _ranges) / sizeof(struct gxspi_range)

#else

#   define WRITE_PROTECT_TABLE(x) \
	.prange = NULL,  \
.count  = 0

#endif
extern struct spi_flash_info s_sflash_info;

static sflash_db_t s_sflash_db_gx[] = {
	/*
	 *En25qXX spi Flash, Eon Silicon Solution Inc. www.eonssi.com
	 *bp3: 0 bottom mode  1 top mode different from others
	 */

	{ // Support for En25f16-100HIP 16 MBit devices.
		En25f16,
		0x10000,
		32,
		0x001c3115,
		0x200000,
		WRITE_PROTECT_TABLE(en25f16),
		(WP_BOTTOM | OTP )//128 byte OTP
	},

	{ // Support for En25q16 16 MBit devices.
		En25q16,
		0x10000,
		32,
		0x001c3015,
		0x200000,
		WRITE_PROTECT_TABLE(en25q16),
		//(WP_BOTTOM | OTP | DUAL_READ | QUAD_READ)//never test dual read speed
		(WP_BOTTOM | OTP | QUAD_READ)//128 byte OTP
	},

	{ // Support for En25qh16-104HIP 16 MBit devices.
		En25qh16,
		0x10000,
		32,
		0x001c7015,
		0x200000,
		WRITE_PROTECT_TABLE(en25qh16),
		(WP_BOTTOM | OTP | DUAL_READ | QUAD_READ)//512 byte OTP
	},

	{ // Support for En25f32 32 MBit devices.
		En25f32,
		0x10000,
		64,
		0x001c3116,
		0x400000,
		WRITE_PROTECT_TABLE(en25f32),
		(WP_BOTTOM | WP_TOP | OTP )//256 byte OTP
	},

	{ // Support for En25q32b-104HIP 32 MBit devices.
		En25q32,
		0x10000,
		64,
		0x001c3016,
		0x400000,
		WRITE_PROTECT_TABLE(en25q32),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ)//256 byte OTP
	},

	{ // Support for En25q64-104HIP 64 MBit devices.
		En25q64,
		0x10000,
		128,
		0x001c3017,
		0x800000,
		WRITE_PROTECT_TABLE(en25q64),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ)//512 byte OTP
	},

	{ // Support for En25q128_d 128 MBit devices.
		En25q128,
		0x10000,
		256,
		0x001c3018,
		0x1000000,
		WRITE_PROTECT_TABLE(en25q128),
		//(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ)//512 byte OTP never test dual read speed
		(WP_BOTTOM | WP_TOP | OTP | QUAD_READ)//512 byte OTP
	},
	/*
	 *F25lXX spi Flash, Elite Semiconductor Memory Technology Inc.
	 *0 top 1 bottom for ESMI Spi Flash
	 */
	{ // Support for f25l16pa  16 MBit devices.
		F25L016,
		0x10000,
		32,
		0x008c2115,
		0x200000,
		WRITE_PROTECT_TABLE(f25l016),
		//(WP_BOTTOM | WP_TOP | OTP | DUAL_READ )          //512 byte OTP
		(WP_BOTTOM | WP_TOP | OTP )          //512 byte OTP never test dual read speed
	},

	{ // Support for F25L032QA 32 MBit devices.
		F25L032,
		0x10000,
		64,
		0x008c2116,
		0x400000,
		WRITE_PROTECT_TABLE(f25l032),
		//(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ)//512 byte OTP never dual read speed
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ)//512 byte OTP
	},

	/*
	 *GD25XX spi Flash, Elite Semiconductor Memory Technology Inc.
	 */
	{ // Support for GD25Q16 16 MBit devices.
		GD25Q16,
		0x10000,
		32,
		0x00c84015,
		0x200000,
		WRITE_PROTECT_TABLE(gd25q16),
		(WP_BOTTOM | WP_TOP | DUAL_READ | QUAD_READ )
	},

	{ // Support for GD25Q32 32 MBit devices.
		GD25Q32,
		0x10000,
		64,
		0x00c84016,
		0x400000,
		WRITE_PROTECT_TABLE(gd25q32),
		(WP_BOTTOM | WP_TOP | DUAL_READ | QUAD_READ )
	},

	{ // Support for GD25Q64 64 MBit devices.
		GD25Q64,
		0x10000,
		128,
		0x00c84017,
		0x800000,
		WRITE_PROTECT_TABLE(gd25q64),
		(WP_BOTTOM | WP_TOP | DUAL_READ | QUAD_READ )
	},

	{ // Support for GD25Q128 128 MBit devices.
		GD25Q128,
		0x10000,
		256,
		0x00c84018,
		0x1000000,
		0,
		0
	},

	/*
	 *M25PXX spi Flash, Micron(Numonyx)
	 */
	{ // Support for FLASH M25P16 16MBit devices.
		M25P016,
		0x10000,
		32,
		0x00202015,
		0x200000,
		WRITE_PROTECT_TABLE(m25p016),
		(WP_TOP )
	},

	{ // Support for FLASH N25Q032PA 32MBit devices.
		N25Q032,
		0x10000,
		64,
		0x0020ba16,
		0x400000,
		WRITE_PROTECT_TABLE(n25q032),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//64 byte OTP
	},

	{ // Support for FLASH N25Q064 64MBit devices.
		N25Q064,
		0x10000,
		128,
		0x0020ba17,
		0x800000,
		WRITE_PROTECT_TABLE(n25q064),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//64 byte OTP
	},

	{ // Support for FLASH M25P128 128MBit devices.
		M25P128,
		0x10000,
		256,
		0x00202018,
		0x1000000,
		WRITE_PROTECT_TABLE(m25p128),
		(WP_TOP)
	},

	{ // Support for FLASH N25Q128 128MBit devices.
		N25Q128,
		0x10000,
		256,
		0x0020ba18,
		0x1000000,
		WRITE_PROTECT_TABLE(n25q128),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//64 byte OTP
	},

	/*
	 *MX25LXX spi Flash
	 */
	{ // Support for Mx25L1606E 16 MBit devices.
		Mx25L16,
		0x10000,
		32,
		0x00c22015,
		0x200000,
		WRITE_PROTECT_TABLE(mx25l16),
		(WP_BOTTOM | WP_TOP | OTP /*| DUAL_READ*/ )// 64 byte OTP
	},

	{ // Support for MX25L3206E 32 MBit devices.
		Mx25L32,
		0x10000,
		64,
		0x00c22016,
		0x400000,
		WRITE_PROTECT_TABLE(mx25l32),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ)//64 byte OTP
	},

	{ // Support for Mx25L6406E 64 MBit devices.
		Mx25L64,
		0x10000,
		128,
		0x00c22017,
		0x800000,
		WRITE_PROTECT_TABLE(mx25l64),
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ)//64 byte OTP
	},

	{ // Support for Mx25L12835E 128 MBit devices.
		Mx25L128,
		0x10000,
		256,
		0x00c22018,
		0x1000000,
		WRITE_PROTECT_TABLE(mx25l128),
		//(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//256 byte OTP never test dual read speed
		(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//256 byte OTP
	},

	/*
	 *W25QXX spi Flash, Winbond
	 *default CMP = 0, which is default value for Winbond Spi Flash
	 */
	{ // Support for W25Q16BV /W25Q16 16 MBit devices.
		W25Q16,
		0x10000,
		32,
		0x00ef4015,
		0x200000,
		WRITE_PROTECT_TABLE(w25q16),
		(WP_BOTTOM | WP_TOP | WP_UNIFORM | OTP | DUAL_READ | QUAD_READ | QUAD_PP)
	},

	{ // Support for W25Q32BV /W25Q32 32 MBit devices.
		W25Q32,
		0x10000,
		64,
		0x00ef4016,
		0x400000,
		WRITE_PROTECT_TABLE(w25q32),
		(WP_BOTTOM | WP_TOP | WP_UNIFORM | OTP | DUAL_READ | QUAD_READ | QUAD_PP)
	},

	{ // Support for W25Q32DW 32 MBit devices.
		W25Q32DW,
		0x10000,
		64,
		0x00ef6016,
		0x400000,
		WRITE_PROTECT_TABLE(w25q32),
		(WP_BOTTOM | WP_TOP | WP_UNIFORM | OTP | DUAL_READ | QUAD_READ | QUAD_PP)
	},

	{ // Support for W25Q64BV /W25Q64 64 MBit devices.
		W25Q64,
		0x10000,
		128,
		0x00ef4017,
		0x800000,
		WRITE_PROTECT_TABLE(w25q64),
		(WP_BOTTOM | WP_TOP | WP_UNIFORM | OTP | DUAL_READ | QUAD_READ | QUAD_PP)
	},

	{ // Support for W25Q128BV /W25Q128 128 MBit devices.
		W25Q128,
		0x10000,
		256,
		0x00ef4018,
		0x1000000,
		WRITE_PROTECT_TABLE(w25q128),
		//(WP_BOTTOM | WP_TOP | WP_UNIFORM | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//256 byte OTP never test dual read speed
		(WP_BOTTOM | WP_TOP | WP_UNIFORM | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//256 byte OTP
	},

	/*
	 *S25FLXX spi Flash, Spansion
	 *for some reasons, not support write protect
	 */

	{ // Support for S25FL032P 32 MBit devices.
		S25FL032,
		0x10000,
		64,
		0x00010215,
		0x400000,
		WRITE_PROTECT_TABLE(s25fl032),
		(WP_BOTTOM | WP_TOP | OTP /*| DUAL_READ */| QUAD_READ | QUAD_PP)
	},

	{ // Support for S25FL064P 64 MBit devices.
		S25FL064,
		0x10000,
		128,
		0x00010216,
		0x800000,
		WRITE_PROTECT_TABLE(s25fl064),
		(WP_BOTTOM | WP_TOP | OTP /*| DUAL_READ */| QUAD_READ | QUAD_PP)
	},

	{ // Support for S25FL128P 128 MBit devices.
		S25FL128,
		0x10000,
		256,
		0x00012018,
		0x1000000,
		WRITE_PROTECT_TABLE(s25fl128),
		//(WP_BOTTOM | WP_TOP | OTP | DUAL_READ | QUAD_READ | QUAD_PP)//never test for dual read speed
		(WP_BOTTOM | WP_TOP | OTP | QUAD_READ | QUAD_PP)
	}
};

//
// Serial Flash operations
//

static int  sflash_gx_detect(sflash_op_t ** pop, sflash_db_t ** pdb, int verbose);
static void sflash_gx_chiperase(sflash_db_t * pdb);
static void sflash_gx_sectorerase(sflash_db_t * pdb, uint32_t addr);
static void sflash_gx_pageprogram(sflash_db_t * pdb, uint32_t addr,
		uint8_t *data, uint32_t len);
static int  sflash_gx_readl(sflash_db_t * pdb, uint32_t addr,
		uint8_t *to, uint32_t len);

sflash_op_t g_sflash_op_gx =
{
	.vendor           = SFLASH_VENDOR_GX,
	.sflash_list      = s_sflash_db_gx,
	.detect           = sflash_gx_detect,
	.chiperase        = sflash_gx_chiperase,
	.sectorerase      = sflash_gx_sectorerase,
	.pageprogram      = sflash_gx_pageprogram,
	.readl            = sflash_gx_readl,
};

/*
 *spi flash operation etc
 */
int sflash_gx_readid(uint32_t *pvendor, uint32_t *pdevice)
{
	uint32_t data ;
	uint32_t time = 1;


	sflash_writel((GX_CMD_READID << 24) | 0);
ENTRY:
	spi_set_transfer_byte(0);
	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	spi_start_work();
	spi_csoutput_disable();

	spi_set_transfer_byte(3);
	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	//sflash_writel(0);
	spi_start_work();
	data = sflash_readl();
	spi_csoutput_disable();

	if((0 == data) && (time--))
	{
		sflash_writel((GX_CMD_READID_BAK << 24) | 0);
		goto ENTRY;
	}

	*pvendor = (uint32_t)(data >> 16) & 0xFF;
	*pdevice = (uint32_t)(data) & 0xFFFFFF;

	//printf("data = %x \r\n", data);

	return 0;
}


static int sflash_gx_detect(sflash_op_t ** pop, sflash_db_t ** pdb, int verbose)
{
	int model                     = -1;
	uint32_t i                = 0;
	uint32_t  index           = 0;
	uint32_t  symbol          = 0;
	uint32_t  vendorid        = 0;
	uint32_t  deviceid        = 0;
	uint8_t symbol_char[4]  ={0};

	sflash_gx_readid(&vendorid, &deviceid);

	for(i = 0; s_sflash_db_gx[i].deviceid; i++)
	{
		if(deviceid == s_sflash_db_gx[i].deviceid)
		{
			index = i;
			model = s_sflash_db_gx[i].model;
			break;
		}
	}

	if (model < 0)
	{
		//
		////if the spi flash not supported/exit, we assume it is SFLASH_MX_25L3205 to test
		//
		model = Mx25L32;

		for(i = 0; s_sflash_db_gx[i].deviceid; i++){
			if(model == s_sflash_db_gx[i].model){

				index = i;
				break;
			}
		}
		sflash_gx_readl(&s_sflash_db_gx[index], 0x0, symbol_char, 0x4);

		symbol = symbol_char[0] | symbol_char[1]<<8|symbol_char[2]<<16|symbol_char[3]<<24;
		/*
		 *fix the bug for fast read, and unnecessary to judge spi
		 */
#if 0
		if(0x55aa55aa != symbol)
		{
			*(volatile uint32_t*)DRAMBASE = NO_FLASH;

			model = -1;

			s_sflash_info.model = model;

			puts("Spi Flash not exit/DDR freq high, please check ! \r\n");

			return model;
		}
#endif

		puts("\r\n Warning Spi Flash unsupported, please info nationalchip\r\n");
		printf("\r\nvendorid = %x deviceid = %x\r\n", vendorid, deviceid);
	}


	*pop = &g_sflash_op_gx;
	*pdb = &s_sflash_db_gx[index];

	s_sflash_info.index = index;

	return model;
}


static void sflash_gx_chiperase(sflash_db_t * pdb)
{
	int status;
	spi_reset_work();

	sflash_commandops(GX_CMD_WREN);

	spi_sendcommand(GX_CMD_CE);
	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	spi_start_work();
	spi_csoutput_disable();

	do{
		status = sflash_readstatus1();
	}while (status & GX_STAT_WIP);

	sflash_commandops(GX_CMD_WRDI);
}

static void sflash_gx_sectorerase(sflash_db_t * pdb, uint32_t addr)
{
	int status;
	spi_reset_work();

	sflash_commandops(GX_CMD_WREN);

	sflash_writel((GX_CMD_BE << 24) | addr);
	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	spi_start_work();
	spi_csoutput_disable();

	do {
		status = sflash_readstatus1();
	} while (status & GX_STAT_WIP);

}

static void sflash_gx_pageprogram(sflash_db_t * pdb, uint32_t addr,
		uint8_t *data, uint32_t len)
{
	int i;
	int status;
	uint32_t write_data;
	uint8_t *ptr = data;
	uint32_t page_num = 0;
	uint32_t tmp_len = 0;

	spi_reset_work();

	if(addr % GX_PAGESIZE)
	{
		tmp_len = GX_PAGESIZE - (addr % GX_PAGESIZE);
		if(tmp_len <= len)
		{
			sflash_commandops(GX_CMD_WREN);
			sflash_writel((GX_CMD_PP << 24) | (addr & 0x00FFFFFF));
			spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
			spi_start_work();
			for(i = 0; i < (tmp_len / 4); i++)
			{
				write_data = (*ptr++)<<24;
				write_data |= (*ptr++)<<16;
				write_data |= (*ptr++)<<8;
				write_data |= (*ptr++);
				sflash_writel(write_data);
				spi_start_work();
			}
			spi_set_transfer_byte(0);
			for(i = 0; i < (tmp_len % 4); i++)
			{
				write_data = *ptr++;
				sflash_writeb(write_data);
				spi_start_work();
			}
			spi_csoutput_disable();
			do {
				status = sflash_readstatus1();
			} while (status & GX_STAT_WIP);
			sflash_commandops(GX_CMD_WRDI);
			addr = addr + tmp_len;
			len = len - tmp_len;
		}
	}

	page_num = len / GX_PAGESIZE;
	for(i = 0; i < page_num; i++) {
		int j;

		for(j = 0; j < GX_PAGESIZE; j+=4, ptr += 4)
			if (*(uint32_t*)ptr != 0xffffffff) {
				ptr -= j;
				break;
			}

		if(j != GX_PAGESIZE) {
			sflash_commandops(GX_CMD_WREN);
			sflash_writel((GX_CMD_PP << 24) | (addr & 0x00FFFFFF));
			spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
			spi_start_work();
			for(j = 0; j < GX_PAGESIZE / 4; j++)
			{
				write_data = (*ptr++)<<24;
				write_data |= (*ptr++)<<16;
				write_data |= (*ptr++)<<8;
				write_data |= (*ptr++);
				sflash_writel(write_data);
				spi_start_work();
			}
			spi_csoutput_disable();
			do {
				status = sflash_readstatus1();
			} while (status & GX_STAT_WIP);
			sflash_commandops(GX_CMD_WRDI);
		}

		addr += GX_PAGESIZE;
	}

	tmp_len =  len % GX_PAGESIZE;
	if(tmp_len > 0)
	{
		sflash_commandops(GX_CMD_WREN);
		sflash_writel((GX_CMD_PP << 24) | (addr & 0x00FFFFFF));
		spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
		spi_start_work();
		for(i = 0; i < (tmp_len / 4); i++)
		{
			write_data = (*ptr++)<<24;
			write_data |= (*ptr++)<<16;
			write_data |= (*ptr++)<<8;
			write_data |= (*ptr++);
			sflash_writel(write_data);
			spi_start_work();
		}
		spi_set_transfer_byte(0);
		for(i = 0; i < (tmp_len % 4); i++)
		{
			write_data = *ptr++;
			sflash_writeb(write_data);
			spi_start_work();
		}
		spi_csoutput_disable();
		do {
			status = sflash_readstatus1();
		} while (status & GX_STAT_WIP);
		sflash_commandops(GX_CMD_WRDI);
	}
}

static void sflash_gx_freadl(sflash_db_t * pdb, uint32_t addr,
		uint8_t *to, uint32_t len)
{
	uint32_t i, data;
	int word_len, tmp_len;
	uint8_t *ptr = to;

	spi_reset_work();

	word_len   = (len >> 2);
	word_len <<= 2;
	tmp_len    = len & 3;

	sflash_writel((GX_CMD_READ << 24) | addr);

	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	spi_start_work();

	for (i = 0; i < word_len; i += 4)
	{
		spi_start_work();
		data                = sflash_readl();	//modify by huangjb20120511 必须等待spi总线操作完成才能读数据
		//*(uint32_t*)ptr = swab32(data);
		*ptr++ = (data >> 24) & 0xff;
		*ptr++ = (data >> 16) & 0xff;
		*ptr++ = (data >> 8) & 0xff;
		*ptr++ = data & 0xff;
	}

	if (tmp_len)
	{
		spi_start_work();
		data = sflash_readl();

		for(i = 0; i < tmp_len; i++)
		{
			*ptr++ = ((data >> 24) & 0xff);
			data   = data << 8;
		}
	}
	__raw_writel(SFLASH_CONTROL_VALUE, REG_BASE_SPIFLASH + SFLA_SPI_CR);

	spi_csoutput_disable();
}

static void sflash_gx_dual_readl_bulk(sflash_db_t * pdb, uint32_t addr,
		uint8_t *to, uint32_t len)
{
	uint32_t i, data;
	uint32_t spi_ctrl;
	int k_num;
	uint8_t *ptr = to;
	spi_reset_work();
	if(len >= 4)
	{
		sflash_writel((GX_CMD_DREAD << 24) | (addr & 0xffffff));
		spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
		spi_start_work();

		spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
		spi_ctrl |= (0x1 << 22);                                   //dual read
		__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);

		spi_start_work();
		data      	= sflash_readl();
		*ptr++     	= ((data >> 8) & 0xff);
		*ptr++     	= ((data >> 0) & 0xff);

		addr      	+= 2;
		len      	-= 2;
		k_num  		= len >> 2;
		if(k_num == 0)
		{
			spi_csoutput_disable();
			spi_reset_work();
			goto LAST;
		}
		for(i = 0; i < k_num; i++)
		{
			spi_start_work();
			data   = sflash_readl();
			*ptr++ = ((data >> 24) & 0xff);
			*ptr++ = ((data >> 16) & 0xff);
			*ptr++ = ((data >> 8)  & 0xff);
			*ptr++ = ((data >> 0)  & 0xff);
			addr += 4;
			len  -= 4;
		}
		spi_csoutput_disable();

	}
LAST:
	spi_reset_work();
	if(len)
	{
		sflash_writel((GX_CMD_READ << 24) | (addr & 0xffffff));
		spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
		spi_start_work();
		spi_start_work();
		data      	= sflash_readl();
		switch(len)
		{
			case 1:
				*ptr++ = ((data >> 24) & 0xff);
				break;
			case 2:
				*ptr++ = ((data >> 24) & 0xff);
				*ptr++ = ((data >> 16) & 0xff);
				break;
			case 3:
				*ptr++ = ((data >> 24) & 0xff);
				*ptr++ = ((data >> 16) & 0xff);
				*ptr++ = ((data >> 8) & 0xff);
				break;
			default:
				break;
		}
		spi_csoutput_disable();
	}
}

static int sflash_gx_readl(sflash_db_t * pdb, uint32_t addr,
		uint8_t *to, uint32_t len)
{

	if(pdb->param & DUAL_READ)
		sflash_gx_dual_readl_bulk( pdb,  addr, to, len);
	else
		sflash_gx_freadl( pdb, addr, to, len);
	return 0;
}

