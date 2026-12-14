extern void icache_flush(void);
#include "stdio.h"
#include "string.h"
#include "config.h"

#include "zlib.h"
#include "boot.h"
#include "romfs.h"
#include "flash.h"
#include "load_kernel.h"
#include "gx_api.h"

#ifdef CONFIG_ENABLE_OTA
#include "gxota.h"
#endif

/******************************************************************
 *
 * rtc is mainly used for caculate the time of loader
 *
 ******************************************************************/
#ifdef CONFIG_ENABLE_RTC
#include <rtc.h>
extern unsigned long g_start_time;
extern unsigned long g_end_time;
#endif

#if 0
#define BOOT_DBG(...)                printf( __VA_ARGS__ )
#else
#define BOOT_DBG(...)
#endif

extern unsigned long dram_size;
extern void boot_ecos(u32 addr);
extern void boot_linux(unsigned int addr);

void mem_printf(char *buf, size_t mem) {
	char *fmt[] = {"%d", "%dk", "%dm"};
	int id = 0;

	if ((mem & 0xFFFFF) == 0) {
		id = 2;
		mem >>= 20;
	}
	else if ((mem & 0x3FF) == 0) {
		id = 1;
		mem >>= 10;
	}

	sprintf(buf, fmt[id], mem);
}

#define CMDLINE_MAGIC	0xa2a25441
static unsigned int bootstr_cmdline[2048/4];

void cmdline_append(const char *str)
{
	struct tag *params = (struct tag *)bootstr_cmdline;

	strcat(params->u.cmdline.cmdline, str);
	strcat(params->u.cmdline.cmdline, " ");
}

void create_cmdline(const char *cmdline)
{
	struct tag *params = (struct tag *)bootstr_cmdline;
	const char *buf;

	params->hdr.tag = 0x54410003; /* MAGIC */
	params->hdr.size = 512;

	cmdline_append(cmdline);

	params = tag_next(params);

	params->hdr.tag = 0x0;
	params->hdr.size = 0;

	buf = (const char *)bootstr_cmdline;
	/* use for gdb debug to transfer cmdline */
	asm volatile(
		"lrw	r7, %0\n\t"
		"mtcr	r7, ss2\n\t"
		"ld	r7, %1\n\t"
		"mtcr	r7, ss3\n\t"
		:
		:"i"(CMDLINE_MAGIC),"m"(buf)
		:"r7"
	);
}

void partition_info_cmdline(struct partition_table *tbl, char *cmdline_addr)
{
	int i;

	/* no partition */
	if (tbl->count == 0)
		return;

	for (i = 0; i < tbl->count; i++) {
		if (tbl->tables[i].file_system_type == HIDE)
			continue;
		mem_printf(cmdline_addr + strlen(cmdline_addr), tbl->tables[i].total_size);
		strcat(cmdline_addr, "@");
		mem_printf(cmdline_addr + strlen(cmdline_addr), tbl->tables[i].start_addr);

		sprintf(cmdline_addr + strlen(cmdline_addr), "(%s),", tbl->tables[i].name);
	}

	cmdline_addr[strlen(cmdline_addr) - 1] = ';';
}

void setup_start_tag(struct tag *params)
{
	params->hdr.tag = ATAG_CORE;
	params->hdr.size = tag_size(tag_core);
	params->u.core.flags = 0;
	params->u.core.pagesize = 0;
	params->u.core.rootdev = 0;
	params = tag_next(params);
}

void setup_memory_tags (struct tag *params)
{
	params->hdr.tag = ATAG_MEM;
	params->hdr.size = tag_size(tag_mem32);
	params->u.mem.start = DRAMBASE;
	params->u.mem.size = dram_size<<20;
	params = tag_next(params);
}

void setup_commandline_tag(struct tag *params, char *commandline)
{
	char *p;

	if (!commandline)
		return;

	for (p = commandline; *p == ' '; p++) ;

	if (*p == '\0')
		return;

	params->hdr.tag = ATAG_CMDLINE;
	params->hdr.size = (sizeof(struct tag_header) + strlen(p) + 1 + 4) >> 2;
	strcpy(params->u.cmdline.cmdline, p);
	params = tag_next(params);
}

void setup_end_tag(struct tag *params)
{
	params->hdr.tag  = ATAG_NONE;
	params->hdr.size = 0;
}

void rtc_printf(void)
{
#ifdef CONFIG_ENABLE_RTC
	g_end_time = gxos_get_rtc_time_ms();
	rtc_time_stop();
	printf("The total boot time is: %lu s (%lu ms)\r\n", (g_end_time-g_start_time)/1000, (g_end_time-g_start_time));
#endif
}

/*
 * Run Linux & Ecos
 */
#ifdef CONFIG_ARCH_CKMMU_GX3201
unsigned long memparse(char *ptr, char **retptr)
{
        char *endptr;   /* local pointer to end of parsed string */

        unsigned long ret=0;
        ret = simple_strtoull(ptr, &endptr, 0);

        switch (*endptr) {
        case 'G':
        case 'g':
                ret <<= 10;
        case 'M':
        case 'm':
                ret <<= 10;
        case 'K':
        case 'k':
                ret <<= 10;
                endptr++;
        default:
                break;
        }

        if (retptr)
                *retptr = endptr;

        return ret;
}
int memsize_parse(unsigned long *p_act_size)
{
	char cmdline[2048] = {0};
	char *p;
	unsigned long long total_size = 0;
	strcpy(cmdline, CONFIG_CMDLINE_VALUE);
	if ( (p = strstr(cmdline, "mem=")) != NULL) {
		p += strlen("mem=");
		total_size += memparse(p, &p);
	}
	if ( (p = strstr(cmdline, "videomem=")) != NULL) {
		p += strlen("videomem=");
		total_size += memparse(p, &p);
	}
	if ( (p = strstr(cmdline, "fbmem=")) != NULL) {
		p += strlen("fbmem=");
		total_size += memparse(p, &p);
	}
	total_size = total_size >> 20;
	if ((total_size % 64) != 0) {
		printf("warning: cmdline transfer total size is not a multiple of 64, please check the cmdline.\n");
		return -1;
	}
	printf("the memsize parsed from cmdline is %dM.\n", (unsigned int)total_size);
	*p_act_size = total_size;
	return 0;
}

extern struct partition_table *flash_entry[];
extern int flash_get_type(void);
extern void flash_switch_type(int type);
extern int flash_get_device_map(char *map);
extern int partition_mtd_count(struct partition_table *tbl);

void mtdparts_init(void)
{
	char map[3];
	char mtdparts_end[] = "mtdparts_end";
	char *p, *tail, *tmp, *mtdparts;
	int type;

	type = flash_get_type();
	flash_get_device_map(map);

	{
		char end_str[] = "mtdparts_end ";

		p = strstr((char *)bootstr_cmdline + 8, "m25p80_extend=1");
		if (p == NULL)
			p = strstr((char *)bootstr_cmdline + 8, "mtdparts=");
		if (p != NULL) {
			tail = strstr((char *)bootstr_cmdline + 8, end_str) + strlen(end_str);
			tmp = malloc(strlen(tail) + 1);
			strcpy(tmp, tail);
			memset(p, 0, strlen(p));
			strcpy(p, tmp);
			free(tmp);
		}
	}

	if (strstr((char *)bootstr_cmdline + 8, "root=") == NULL) {
		const int root_len = 42;
		char root[root_len];
		struct partition_info *part;

		memset(root, 0, root_len);
		part = partition_get("rootfs");
		if (part == NULL)
			part = partition_get("root");
		if (part) {
			char dev_map[3];
			int offset = 0;
			int cur = flash_get_type();

			flash_get_device_map(dev_map);
			if (cur == 0) {
				if (dev_map[2] == 1)
					offset = partition_mtd_count(flash_entry[2]);
			} else if (cur == 1) {
				if (dev_map[0] == 1)
					offset = partition_mtd_count(flash_entry[0]);
				if (dev_map[2] == 1)
					offset += partition_mtd_count(flash_entry[2]);
			}
			sprintf(root, "root=/dev/mtdblock%d", part->mtd_id + offset);
			cmdline_append(root);
		}
	}

	mtdparts = malloc(2048);
	if (mtdparts == NULL) {
		printf("error: malloc fail! file: %s, line: %d\n", __FILE__, 486);
		return;
	}
	memset(mtdparts, 0, 2048);
	strcat(mtdparts, "mtdparts=");
	if (map[0] == 1) {
		flash_switch_type(0);
		strcat(mtdparts, "m25p80:");
		partition_info_cmdline(flash_entry[0], mtdparts);
	}
	if (map[1] == 1) {
		flash_switch_type(1);
		strcat(mtdparts, "spi_nand:");
		partition_info_cmdline(flash_entry[1], mtdparts);
	} else if (map[2] == 1) {
		flash_switch_type(2);
		strcat(mtdparts, "gx320x:");
		partition_info_cmdline(flash_entry[2], mtdparts);
	}
	mtdparts[strlen(mtdparts) - 1] = '\0';
	cmdline_append(mtdparts);
	cmdline_append(mtdparts_end);
	flash_switch_type(type);
	free(mtdparts);
}

void run_kernel(u32 addr)
{
	void (*theKernel) ( unsigned int, char*) = (void (*) (unsigned int, char*))addr;

	rtc_printf();
	dcache_flush();
	icache_flush();
	(*theKernel)(CMDLINE_MAGIC, (char *)bootstr_cmdline);  /* MAGIC */
}

#elif defined(CONFIG_ARCH_ARM_GX3200)
int memsize_parse(unsigned long *p_act_size)
{
	return 0;
}
static int bootargs_probe(struct tag *params)
{
	int i, flag = 0;
	char bootmagic[7]  = "55aa";
	char gxmemmagic[12] = "gxmem    = ";
	char gxmemblank[7] = "      ";
	char bootstr[2048] = {0};

	gxflash_readdata((u32)0x60000,(u8*) bootstr,(u32)2048);

	if (strncmp(bootstr, bootmagic, strlen(bootmagic)))
		return -1;

	for(i = 0; i < strlen(bootstr); i++)
	{
		if(bootstr[i] == '\n'){

			bootstr[i] = '\0';
			break;
		}
	}

	for(i=0 ; i < strlen(bootstr); i++)
	{
		if (!strncmp((bootstr + i), gxmemmagic, strlen(gxmemmagic)))
		{
			flag++;

			if(flag > 1){

				strncpy((bootstr + i), gxmemblank, strlen(gxmemmagic));
				i += strlen(gxmemmagic);
			}
		}
	}

	/*
	 *gxmem commandline, if not found, fill the commandline
	 */

	if(!flag)
		sprintf(bootstr, "gxmem=%d", (u32)(dram_size - CONFIG_FREEBUFFERSIZE));

	setup_commandline_tag(params, bootstr + 4);

	return 0;
}

void create_cmdline(const char *bootstr)
{
#ifdef CONFIG_ENABLE_CMDLINE
#define CONFIG_LINUX_ARCH_NUMBER    1099

	struct tag *params = (struct tag *) KERNEL_PARAMS;

	setup_start_tag(params);
	params = tag_next(params);
	setup_memory_tags(params);
	params = tag_next(params);

	if (bootargs_probe(params))
	{
		/*
		 *gxmem commandline
		 */
		sprintf((char *)(bootstr + strlen(bootstr)), " gxmem=%dm", (u32)(dram_size - (u32)CONFIG_FREEBUFFERSIZE));

		partition_info_cmdline((char *)(bootstr + strlen(bootstr)));

		setup_commandline_tag(params, (char *)bootstr);
		params = tag_next(params);
	}

	setup_end_tag(params);
#endif
}

void run_kernel(u32 addr)
{
	char bootstr[2048] = CONFIG_CMDLINE_VALUE;
	create_cmdline((const char*)bootstr);
	void (*theKernel) (int, int, u32) = (void (*) (int, int, u32))addr;
	printf("starting boot kernel ...\r\n");
	(*theKernel)(0, CONFIG_LINUX_ARCH_NUMBER, 0xc0000100);
}

#endif

#define KERNEL_MAX_SIZE		0x3f60000

int doboot_kernel(struct partition_info *partition)
{
	const char *kernel_names[] = {
		"ecos.bin.lzma",
		"ecos.bin.gz",
		"vmlinux",
		NULL,
	};

	if (partition != NULL) {
		struct part_info part;
		unsigned char *buf;
		unsigned int size;
		const char **p;
		int ret;

		part.partition = partition;
		part.dest = LOAD_KERNEL_ADDR;
		partition->main_size = partition->total_size - partition->reserve_size;
		if (partition->main_size > KERNEL_MAX_SIZE) {
			printf("error:partiton_size(0x%x) > max kernel dramsize(0x%x).\n", partition->main_size, KERNEL_MAX_SIZE);
			return -1;
		}

		/* clears decompress section, if not, will fail for GX3200 boot */
		memset((void *)LOAD_KERNEL_ADDR, 0, 0xc00000);

		size = part.partition->main_size;
		if (get_image_buf() == NULL) {
			buf = page_malloc(size);
			if (buf == NULL) {
				printf("page malloc kernel_image_buf failed : %s %s %d\n", __FILE__, __func__, 979);
				return -1;
			}
			partition_read(part.partition, 0, buf, size);
			set_image_buf(buf);
		}

		strcmp(partition->name, "OTA");
		for (p = kernel_names; *p; p++) {
			const char *name = *p;
			if (get_image_buf())
				ret = loader_buffer(&part, name, get_image_buf(), 0);
			else
				ret = loader_file(&part, name, 0);
			if (ret == 0) {
				run_kernel(part.dest);
				return 0;
			}
		}

		printf("not find image/fs, read partition directly.\n");
		if (get_image_buf()) {
			memcpy((void *)part.dest, get_image_buf(), part.partition->main_size);
			run_kernel(part.dest);
			return 0;
		}
		partition_read(part.partition, 0, (void *)part.dest, part.partition->main_size);
		run_kernel(part.dest);
		return 0;
	}
	printf("No found kernel partition!!!\n");

	return -1;
}

void doboot(int argc, const char **argv)
{
	const char *name = "KERNEL";
	struct partition_info *partition;

	if (argc > 1) {
		if (strncasecmp(argv[1], "OTA", 7) == 0)
			printf("warning: entry ota failed, entry kernel!\n");
		else
			name = argv[1];
	}

	partition = partition_get(name);
	if (partition == NULL)
		printf("error: no partition found\n");
	else
		doboot_kernel(partition);
}

#ifdef CONFIG_ENABLE_LOGO
#define LOGO_MAX_SIZE		0x100000
extern char logo_partition_name[];
extern char logo_file_name[];
extern enum cvbs_mode_enum g_cvbs_mode;
extern enum ypbpr_hdmi_mode_enum g_ypbpr_hdmi_mode;
void gx_show_logo(void)
{
	u32 logo_max_size       = LOGO_MAX_SIZE;
	struct part_info part;
	struct partition_info *logo_partition;

	logo_partition = partition_get(logo_partition_name);
	if (logo_partition != NULL) {
		part.partition = logo_partition;
		if((logo_max_size < part.partition->total_size) && (strcmp(logo_partition_name, PARTITION_LOGO) == 0))
			printf("warning:logo_max_size(0x%x) < partition->total_size(0x%x).\n", logo_max_size, part.partition->total_size);
		part.dest = (u32)page_malloc(logo_max_size);
		loader_file(&part, logo_file_name, 0);
		platform_show_logo((u8*)part.dest, logo_max_size, g_cvbs_mode, g_ypbpr_hdmi_mode);
		page_free((u8*)part.dest);
	}
}
#endif

