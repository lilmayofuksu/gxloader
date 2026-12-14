#include "stdio.h"
extern void udelay(unsigned int usec);
#include "string.h"
#include "partition.h"
#include "boot.h"
#include "usb.h"

void __attribute__((weak)) doboot(int argc, const char **argv)
{
	struct partition_info *p = partition_get(argc > 1 ? argv[1] : PARTITION_KERNEL);

	if (p == NULL)
		printf("error: no partition found\n");
	else
		doboot_kernel(p);
}

void __attribute__((weak)) wdt_reboot(int ms) { }
unsigned long long __attribute__((weak)) gx_timer_get_us(void) { return 0; }
unsigned int __attribute__((weak)) gx_timer_get_ms(void) { return 0; }
void __attribute__((weak)) gx_timer_delay_us(unsigned int us) { udelay(us); }
void __attribute__((weak)) gx_timer_init(void) { }

int __attribute__((weak)) gxflash_otp_lock(void) { return -1; }
int __attribute__((weak)) gxflash_otp_status(unsigned char *status) { return -1; }
int __attribute__((weak)) gxflash_otp_erase(void) { return -1; }
int __attribute__((weak)) gxflash_otp_write(unsigned int addr, unsigned char *buf, unsigned int len) { return -1; }
int __attribute__((weak)) gxflash_otp_read(unsigned int addr, unsigned char *buf, unsigned int len) { return -1; }
int __attribute__((weak)) gxflash_otp_get_region(int *region) { return -1; }
int __attribute__((weak)) gxflash_otp_set_region(int region) { return -1; }

int __attribute__((weak)) gx_otp_read(unsigned int addr, unsigned int len, unsigned char *buf) { return -1; }
int __attribute__((weak)) gx_otp_write(unsigned int addr, unsigned int len, unsigned char *buf) { return -1; }

int __attribute__((weak)) print_partition_extended(block_dev_desc_t *dev_desc, int ext_part_sector, int relative) { return 0; }
int __attribute__((weak)) fat_size(const char *filename, unsigned int *size) { return -1; }
int __attribute__((weak)) file_fat_write(const char *filename, void *buffer, unsigned long maxsize) { return -1; }
