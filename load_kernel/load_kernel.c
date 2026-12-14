#include "stdio.h"
#include "string.h"
#include "types.h"
#include "load_kernel.h"

const struct kernel_loader *loader[] = {
#ifdef ZIMAGE_LOAD
	&zImage_load,
#endif
#ifdef UIMAGE_LOAD
	&uImage_load,
#endif
#ifdef ROMFS_LOAD
	&romfs_load,
#endif
#ifdef CRAMFS_LOAD
	&cramfs_load,
#endif
	NULL
};

int loader_file(struct part_info *part, const char *filename)
{
	int i, size, ret;
	void *buf;

	for (i = 0; loader[i]; i++) {
		size = loader[i]->header_size();
		buf = malloc(size);
		partition_read(part->partition, 0, buf, size);
		ret = loader[i]->check_magic(buf);
		free(buf);
		if (ret != 0)
			continue;

		size = loader[i]->image_size();
		if (size == 0)
			size = part->partition->total_size;
		buf = malloc(size);
		partition_read(part->partition, 0, buf, size);
		ret = loader[i]->load_kernel(&part->dest, buf, filename);
		free(buf);
		if (ret == 0) {
			printf(" error loading kernel!\n");
			return -1;
		}
		return 0;
	}

	printf("not find image/fs, read partition directly.\n");
	partition_read(part->partition, 0, (void*)part->dest, part->partition->total_size);

	return 0;
}
