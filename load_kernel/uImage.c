#include "stdio.h"
#include "string.h"
#include "types.h"
#include "load_kernel.h"
#include "config.h"
#include "util.h"
#include "decompress.h"

/* image head info */
#define IH_MAGIC        0x27051956 /* Image Magic Number     */
#define IH_NMLEN        32         /* Image Name Length      */

/*
 * Legacy format image header,
 * all data in network byte order (aka natural aka bigendian).
 */
typedef struct image_header {
	uint32_t ih_magic;          /* Image Header Magic Number */
	uint32_t ih_hcrc;           /* Image Header CRC Checksum */
	uint32_t ih_time;           /* Image Creation Timestamp  */
	uint32_t ih_size;           /* Image Data Size           */
	uint32_t ih_load;           /* Data  Load  Address       */
	uint32_t ih_ep;             /* Entry Point Address       */
	uint32_t ih_dcrc;           /* Image Data CRC Checksum   */
	uint8_t  ih_os;             /* Operating System          */
	uint8_t  ih_arch;           /* CPU architecture          */
	uint8_t  ih_type;           /* Image Type                */
	uint8_t  ih_comp;           /* Compression Type          */
	uint8_t  ih_name[IH_NMLEN]; /* Image Name                */
} image_header_t;

static image_header_t h;

static int uImage_header_size(void)
{
	return sizeof(image_header_t);
}

static int uImage_image_size(void)
{
	return htonl(h.ih_size) + sizeof(image_header_t);
}

static int uImage_check_magic(void *buf)
{
	h = *(image_header_t *)buf;
	return -(htonl(h.ih_magic) != IH_MAGIC);
}

static int uImage_load_kernel(unsigned long *dest, void *buf, const char *kernel_filename)
{
	unsigned char *data = buf;

	*dest = htonl(h.ih_load);
	printf("uImage_load_kernel.\n");
	if (h.ih_comp) {
		puts("\nDecompress kernel ...");
		if (decompress(data + sizeof(image_header_t), htonl(h.ih_size), (unsigned char *)*dest, CONFIG_FILE_MAX_SIZE) == 0)
			puts("ok\r\n");
		else {
			puts("fail\r\n");
			return 0;
		}
	}
	else
		memcpy((void *)*dest, data + sizeof(image_header_t), htonl(h.ih_size));

	return h.ih_size;
}

struct kernel_loader uImage_load = {
	.header_size = uImage_header_size,
	.check_magic = uImage_check_magic,
	.image_size  = uImage_image_size,
	.load_kernel = uImage_load_kernel,
	.name        = "uImage"
};
