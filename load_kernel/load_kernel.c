#include "stdio.h"
#include "string.h"
#include "types.h"
#include "load_kernel.h"

const struct kernel_loader *loader[] = {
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

static unsigned char *image_buf;

int loader_file(struct part_info *part, const char *filename, unsigned int offset)
{
	int i, size;
	unsigned char *buf;

	for (i = 0; loader[i]; i++) {
		size = loader[i]->header_size();
		if (size == 0)
			continue;
		buf = page_malloc(size);
		partition_read(part->partition, offset, buf, size);
		if (loader[i]->check_magic(buf) != 0) {
			page_free(buf);
			continue;
		}
		page_free(buf);

		size = loader[i]->image_size();
		if (size == 0)
			size = part->partition->main_size;
		buf = page_malloc(size);
		partition_read(part->partition, offset, buf, size);
		if (loader[i]->load_kernel(&part->dest, buf, filename) == 0) {
			printf("error loading file %s!\n", filename);
			page_free(buf);
			return -1;
		}
		page_free(buf);
		return 0;
	}

	return -1;
}

void set_image_buf(unsigned char *buf)
{
	image_buf = buf;
}

unsigned char *get_image_buf(void)
{
	return image_buf;
}

int loader_buffer(struct part_info *part, const char *filename, unsigned char *buf, unsigned int offset)
{
	int i;

	if (buf == NULL) {
		printf("image buff is NULL \n");
		return -1;
	}

	for (i = 0; loader[i]; i++) {
		if (loader[i]->header_size() == 0)
			continue;
		if (loader[i]->check_magic(buf + offset) != 0)
			continue;
		loader[i]->image_size();
		if (loader[i]->load_kernel(&part->dest, buf + offset, filename))
			return 0;
		printf("load %s failed!\n", loader[i]->name);
		return -1;
	}

	return -1;
}
