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
	int i = 0, size;

	for (i = 0; loader[i]; i++) {
		if (loader[i]->check_magic(part)) {
			if ((size = loader[i]->load_kernel(part, filename)) == 0) {
				printf(" error loading kernel!\n");
				return -1;
			}
			break;
		}
	}
	if (loader[i] == NULL) {
		printf("not find image/fs, read partition directly.\n");
		partition_read(part->partition, 0, (void*)part->dest, part->partition->total_size);
	}

	return 0;
}
