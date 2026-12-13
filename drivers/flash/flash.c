/*
 * =====================================================================================
 *
 *       Filename:  flash.c
 *
 *    Description:  abstract the read/write/page/init for spi/nor/nandflash
 *
 *       Compiler:  gcc
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *
 * =====================================================================================
 */

#include "flash.h"
#include "spinor/sflash.h"
#include "stdio.h"

static struct flash_op *flash_ops = NULL;

extern struct flash_op gxflash_nand_ops;
extern struct flash_op gxflash_spi_ops;
extern struct flash_op gxflash_nor_ops;
extern struct flash_op gxflash_spinand_ops;

inline int gxflash_init(void)
{
	int ret     = -1;
	int verbose = 0;

#ifdef CONFIG_ENABLE_NANDFLASH
	ret = gxflash_nand_ops.init(verbose);
	if (ret >= 0)
		flash_ops = &gxflash_nand_ops;
#endif

#ifdef CONFIG_ENABLE_SPINAND
	ret = gxflash_spinand_ops.init(verbose);
	if (ret >= 0)
		flash_ops = &gxflash_spinand_ops;
#endif

#ifdef CONFIG_ENABLE_SFLASH
	ret = gxflash_spi_ops.init(verbose);
	if (ret >= 0)
		flash_ops = &gxflash_spi_ops;
#endif

	if(ret == -1)
		printf("error: gxflash init failed.\n");

	return ret;
}

inline int gxflash_readdata(unsigned int addr, unsigned char *data, unsigned int len)
{
	if(flash_ops->readdata != NULL)
		return flash_ops->readdata(addr, data, len);
	else
		return -1;
}

inline void gxflash_chiperase (void)
{
	if(flash_ops->chiperase != NULL)
		flash_ops->chiperase();
}

inline void gxflash_erasedata(unsigned int addr, unsigned int len)
{
	if(flash_ops->erasedata != NULL)
		flash_ops->erasedata(addr, len);
}

inline int gxflash_pageprogram(unsigned int addr, unsigned char *data, unsigned int len)
{
	if(flash_ops->pageprogram != NULL)
		return flash_ops->pageprogram(addr, data, len);
	else
		return -1;
}

inline void gxflash_test(int argc, char *argv[])
{
	if(flash_ops->test != NULL)
		flash_ops->test(argc, argv);
}

inline void gxflash_calcblockrange(unsigned int addr, unsigned int len, unsigned int *pstart, unsigned int *pend)
{
	if(flash_ops->calcblockrange != NULL)
		flash_ops->calcblockrange(addr, len, pstart, pend);
}

inline int gxflash_badinfo(void)
{
	if(flash_ops->badinfo != NULL)
		return flash_ops->badinfo();
	else
		return -1;
}

inline int gxflash_pageprogram_yaffs2(unsigned int addr, unsigned char *data, unsigned int len)
{
	if(flash_ops->pageprogram_yaffs2 != NULL)
		return flash_ops->pageprogram_yaffs2(addr, data, len);
	else
		return -1;
}

inline int gxflash_readoob(unsigned int addr, unsigned char *data, unsigned int len)
{
	if(flash_ops->readoob != NULL)
		return flash_ops->readoob(addr, data, len);
	else
		return -1;
}

inline int gxflash_writeoob(unsigned int addr, unsigned char *data, unsigned int len)
{
	if(flash_ops->writeoob != NULL)
		return flash_ops->writeoob(addr, data, len);
	else
		return -1;
}

unsigned int gxflash_getsize(void)
{
	if(flash_ops->getsize != NULL)
		return flash_ops->getsize();
	else
		return -1;
}

int gxflash_write_protect_mode(void)
{
	if(flash_ops->write_protect_mode != NULL)
		return flash_ops->write_protect_mode();
	else
		return -1;
}

int gxflash_write_protect_status(void)
{
	if(flash_ops->write_protect_status != NULL)
		return flash_ops->write_protect_status();
	else
		return -1;
}

int gxflash_write_protect_lock(unsigned long addr)
{
	if(flash_ops->write_protect_lock != NULL)
		return flash_ops->write_protect_lock(addr);
	else
		return -1;
}

int gxflash_write_protect_unlock(void)
{
	if(flash_ops->write_protect_unlock != NULL)
		return flash_ops->write_protect_unlock();
	else
		return -1;
}

void flash_switch_type(int flag)
{
	int ret = -1;
	int verbose = 0;
	extern void flash_switch_patch(int flag);
	flash_switch_patch(flag);
	switch(flag){
		case 0:
#ifdef CONFIG_ENABLE_SFLASH
			ret = gxflash_spi_ops.init(verbose);
			if(ret >= 0){
				flash_ops = &gxflash_spi_ops;
				printf("flash driver switch to spinor flash.\n");
			}else
				printf("error: flash driver switch to spinor failed.\n");
#else
			printf("not enable spi nor flash, can't switch.\n");
#endif
			break;
		case 1:
#ifdef CONFIG_ENABLE_SPINAND
			ret = gxflash_spinand_ops.init(verbose);
			if(ret >= 0){
				flash_ops = &gxflash_spinand_ops;
				printf("flash driver switch to spinand flash.\n");
			}else
				printf("error: flash driver switch to spinand failed.\n");
#else
			printf("not enable spi nand flash, can't switch.\n");
#endif
			break;
		case 2:
#ifdef CONFIG_ENABLE_NANDFLASH
			ret = gxflash_nand_ops.init(verbose);
			if(ret >= 0){
				flash_ops = &gxflash_nand_ops;
				printf("flash driver switch to nand flash.\n");
			}else
				printf("error: flash driver switch to nand failed.\n");
#else
			printf("not enable nand flash, can't switch.\n");
#endif
			break;
		default:
			printf("flash switch flag not support.\n");
			break;
	}
}

int flash_get_type(void)
{

#ifdef CONFIG_ENABLE_SFLASH
	if(flash_ops == &gxflash_spi_ops)
		return 0;
#endif

#ifdef CONFIG_ENABLE_SPINAND
	if(flash_ops == &gxflash_spinand_ops)
		return 1;
#endif

#ifdef CONFIG_ENABLE_NANDFLASH
	if(flash_ops == &gxflash_nand_ops)
		return 2;
#endif

	printf("error: flash get type failed.\n");
	return -1;
}

