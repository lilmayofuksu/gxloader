#include "stdio.h"
#include "string.h"
#include "types.h"
#include "load_kernel.h"

#define ZIMAGE_MAGIC 0x016f2818

static int zImage_check_magic(struct part_info *part)
{
	char data[64];
	partition_read(part->partition, 0, data, 64);
	return ((u32 *) data)[9] == ZIMAGE_MAGIC;
}

static u32 zImage_load_kernel(struct part_info *part, const char *kernel_filename)
{
	unsigned long size;
	char data[64];
	partition_read(part->partition, 0, data, 64);
	size = ((u32 *) data)[11] - ((u32 *) data)[10];

	printf("zImage_load_kernel.\n");
	partition_read(part->partition, 0, (void*)part->dest, part->partition->total_size);

	return size;
}

struct kernel_loader zImage_load = {
	check_magic: zImage_check_magic,
	load_kernel: zImage_load_kernel,
	name:	     "zImage"
};

