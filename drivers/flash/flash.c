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
#include "string.h"

static struct flash_op *flash_ops = NULL;

extern struct flash_op gxflash_spi_ops;

void driver_list_init(void);
void spinor_register(void);

int gxflash_init(void)
{
	int ret;

	driver_list_init();
	spinor_register();

	ret = gxflash_spi_ops.init(0);
	if (ret >= 0)
		flash_ops = &gxflash_spi_ops;
	else if (ret == -1)
		printf("error: gxflash init failed.\n");

	return ret;
}

int gxflash_readdata(unsigned int addr, unsigned char *data, unsigned int len)
{
	if (flash_ops->readdata != NULL)
		return flash_ops->readdata(addr, data, len);
	else
		return -1;
}

void gxflash_get_real_offset(unsigned int start, unsigned int offset, unsigned int *real)
{
	if (flash_ops->get_real_offset != NULL)
		flash_ops->get_real_offset(start, offset, real);
	else
		*real = offset;
}

void gxflash_chiperase(void)
{
	if (flash_ops->chiperase != NULL)
		flash_ops->chiperase();
}

void gxflash_erasedata(unsigned int addr, unsigned int len)
{
	if (flash_ops->erasedata != NULL)
		flash_ops->erasedata(addr, len);
}

void gxflash_eraseblock(unsigned int addr, unsigned int len)
{
	if (flash_ops->erasedata != NULL)
		flash_ops->eraseblock(addr, len);
}

int gxflash_pageprogram(unsigned int addr, unsigned char *data, unsigned int len)
{
	if (flash_ops->pageprogram != NULL)
		return flash_ops->pageprogram(addr, data, len);
	else
		return -1;
}

void gxflash_test(int argc, char *argv[])
{
	if (flash_ops->test != NULL)
		flash_ops->test(argc, argv);
}

void gxflash_calcblockrange(unsigned int addr, unsigned int len, unsigned int *pstart, unsigned int *pend)
{
	if (flash_ops->calcblockrange != NULL)
		flash_ops->calcblockrange(addr, len, pstart, pend);
}

int gxflash_badinfo(void)
{
	if (flash_ops->badinfo != NULL)
		return flash_ops->badinfo();
	else
		return -1;
}

int gxflash_pageprogram_yaffs2(unsigned int addr, unsigned char *data, unsigned int len)
{
	if (flash_ops->pageprogram_yaffs2 != NULL)
		return flash_ops->pageprogram_yaffs2(addr, data, len);

	printf("func(%s) is NULL, please check.\n", __func__);
	return -1;
}

char *gxflash_get_name(void)
{
	if (flash_ops->get_name != NULL)
		return flash_ops->get_name();
	else
		return NULL;
}

int gxflash_get_info(int type)
{
	if (flash_ops->get_info != NULL)
		return flash_ops->get_info(type);
	else
		return -1;
}

int gxflash_write_protect_lock(unsigned long addr)
{
	if (flash_ops->write_protect_lock != NULL)
		return flash_ops->write_protect_lock(addr);
	else
		return -1;
}

int gxflash_write_protect_unlock(void)
{
	if (flash_ops->write_protect_unlock != NULL)
		return flash_ops->write_protect_unlock();
	else
		return -1;
}

int flash_get_type(void)
{
	if (flash_ops == &gxflash_spi_ops)
		return 0;

	printf("error: flash get type failed.\n");
	return -1;
}

void flash_switch_type(int flag)
{
	int ret;

	if (flag == flash_get_type())
		return;

	switch (flag) {
	case 0:
		ret = gxflash_spi_ops.init(0);
		if (ret >= 0) {
			flash_ops = &gxflash_spi_ops;
			printf("flash driver switch to spinor flash.\n");
		} else
			printf("error: flash driver switch to spinor failed.\n");
		break;
	case 1:
		printf("not enable spi nand flash, can't switch.\n");
		break;
	case 2:
		printf("not enable nand flash, can't switch.\n");
		break;
	case 3:
		printf("not enable spi nor flash or extend nor flash, can't switch.\n");
		break;
	default:
		printf("flash switch flag not support.\n");
		break;
	}
}

int flash_get_device_map(char *map)
{
	if (map == NULL) {
		printf("error: point is null when get flash device map!");
		return -1;
	}

	memset(map, 0, 3);
	map[0] = 1;
	return 0;
}

int gxflash_otp_lock(void)
{
	if (flash_ops->otp_lock != NULL)
		return flash_ops->otp_lock();
	else
		return -1;
}

int gxflash_otp_status(unsigned char *status)
{
	if (flash_ops->otp_status != NULL)
		return flash_ops->otp_status(status);
	else
		return -1;
}

int gxflash_otp_erase(void)
{
	if (flash_ops->otp_erase != NULL)
		return flash_ops->otp_erase();
	else
		return -1;
}

int gxflash_otp_write(unsigned int addr, unsigned char *data, unsigned int len)
{
	if (flash_ops->otp_write != NULL)
		return flash_ops->otp_write(addr, data, len);
	else
		return -1;
}

int gxflash_otp_read(unsigned int addr, unsigned char *data, unsigned int len)
{
	if (flash_ops->otp_read != NULL)
		return flash_ops->otp_read(addr, data, len);
	else
		return -1;
}

int gxflash_otp_get_region(unsigned int *region)
{
	if (flash_ops->otp_get_region != NULL)
		return flash_ops->otp_get_region(region);
	else
		return -1;
}

int gxflash_otp_set_region(unsigned int region)
{
	if (flash_ops->otp_set_region != NULL)
		return flash_ops->otp_set_region(region);
	else
		return -1;
}

unsigned int gxflash_getsize(void)
{
	if (flash_ops->getsize != NULL)
		return flash_ops->getsize();
	else
		return -1;
}
