/*
 * =====================================================================================
 *
 *       Filename:  flash.h
 *
 *    Description:  the common interface for spi/nor/nandflash
 *
 *       Compiler:  gcc
 *
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *
 * =====================================================================================
 */
#include "../drivers/flash/spinor/sflash.h"
#include "../drivers/flash/nand/gx3201_nand.h"

#ifndef __BOOTLOADER_GXFLASH_H
#define __BOOTLOADER_GXFLASH_H
/* 3 types of flash */
enum {
	NO_FLASH = 0,
	NOR_FLASH,
	SPI_FLASH,
	NAND_FLASH
};

/*
 * flash ops function
 */
struct flash_op {
	int  (*init) (int verbose);
	int  (*readdata)(unsigned int addr, unsigned char *data, unsigned int len);
	void (*chiperase) (void);
	void (*erasedata)(unsigned int addr, unsigned int len);
	int  (*pageprogram)(unsigned int addr, unsigned char *data, unsigned int len);
	void (*test)(int argc, char *argv[]);
	void (*calcblockrange)(unsigned int addr, unsigned int len, unsigned int *pstart, unsigned int *pend);
	int  (*badinfo)(void);
	int  (*pageprogram_yaffs2)(unsigned int addr, unsigned char *data, unsigned int len);
	int  (*readoob)(unsigned int addr, unsigned char *data, unsigned int len);
	int  (*writeoob)(unsigned int addr, unsigned char *data, unsigned int len);
	unsigned int (*getsize)(void);
	int (*write_protect_mode)(void);
	int (*write_protect_status)(void);
	int (*write_protect_lock)(unsigned int addr);
	int (*write_protect_unlock)(void);
};

/*
 * flash_ops interface function
 */

int  gxflash_init(void);
int  gxflash_readdata(unsigned int addr, unsigned char *data, unsigned int len);
void gxflash_chiperase (void);
void gxflash_erasedata(unsigned int addr, unsigned int len);
int  gxflash_pageprogram(unsigned int addr, unsigned char *data, unsigned int len);
void gxflash_test(int argc, char *argv[]);
void gxflash_calcblockrange(unsigned int addr, unsigned int len, unsigned int *pstart, unsigned int *pend);
int  gxflash_badinfo(void);
int  gxflash_pageprogram_yaffs2(unsigned int addr, unsigned char *data, unsigned int len);
int  gxflash_readoob(unsigned int addr, unsigned char *data, unsigned int len);
int  gxflash_writeoob(unsigned int addr, unsigned char *data, unsigned int len);

unsigned int  gxflash_getsize(void);
int  gxflash_write_protect_mode(void);
int  gxflash_write_protect_status(void);
int  gxflash_write_protect_lock(unsigned long addr);
int  gxflash_write_protect_unlock(void);

extern void flash_complete_test(void);

void flash_switch_type(int flag);
int flash_get_type(void);

#endif

