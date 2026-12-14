#include "stdio.h"
#include "string.h"
#include "flash.h"

int __attribute__((weak)) gxflash_get_info(int type)
{
	return type == 3 ? (int)gxflash_getsize() : 0;
}

void __attribute__((weak)) gxflash_eraseblock(unsigned int addr, unsigned int len)
{
	gxflash_erasedata(addr, len);
}

void __attribute__((weak)) gxflash_get_real_offset(unsigned int start, unsigned int offset, unsigned int *real)
{
	*real = offset;
}

int __attribute__((weak)) flash_get_device_map(char *map)
{
	memset(map, 0, 3);
	map[0] = 1;
	return 0;
}

void __attribute__((weak)) mtdparts_init(void)
{
}
