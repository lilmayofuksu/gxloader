#include "stdio.h"
#include "string.h"
#include "types.h"
#include "load_kernel.h"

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

static int uImage_check_magic(struct part_info *part)
{
	image_header_t h;
	partition_read(part->partition, 0, &h, sizeof(image_header_t));

	return htonl(h.ih_magic) == IH_MAGIC;
}

static u32 uImage_load_kernel(struct part_info *part, const char *kernel_filename)
{
	image_header_t h;
	partition_read(part->partition, 0, &h, sizeof(image_header_t));
	h.ih_load  = htonl(h.ih_load);
	h.ih_size  = htonl(h.ih_size); //big endian to little endian

	printf("uImage_load_kernel.\n");
	partition_read(part->partition, 64, (void*)h.ih_load, h.ih_size);
	part->dest = h.ih_load;

	return h.ih_size;
}

struct kernel_loader uImage_load = {
	.check_magic = uImage_check_magic,
	.load_kernel = uImage_load_kernel,
	.name        = "uImage"
};

