#include "stdio.h"
#include "string.h"
#include "types.h"
#include "load_kernel.h"

#define ZIMAGE_MAGIC 0x016f2818

static int zImage_header_size(void)
{
	return 64;
}

static int zImage_check_magic(void *buf)
{
	return (((u32 *)buf)[9] == ZIMAGE_MAGIC) - 1;
}

static int zImage_image_size(void)
{
	return 0;
}

static int zImage_load_kernel(unsigned long *dest, void *buf, const char *kernel_filename)
{
	printf("zImage_load_kernel.\n");
	memcpy((void *)*dest, buf, ((u32 *)buf)[11] - ((u32 *)buf)[10]);

	return 1;
}

struct kernel_loader zImage_load = {
	.header_size = zImage_header_size,
	.check_magic = zImage_check_magic,
	.image_size  = zImage_image_size,
	.load_kernel = zImage_load_kernel,
	.name        = "zImage"
};
