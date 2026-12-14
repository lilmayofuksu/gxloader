#include "spi_nor.h"

void __attribute__((weak)) gxspi_flash_wait_ready(struct spi_device *spi) { }
int __attribute__((weak)) gxspi_flash_calc_range(struct gxspi_flash *flash, u32 *len) { return 0; }
int __attribute__((weak)) spi_nor_write_protect_lock(struct gxspi_flash *flash, u32 protect_len) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_erase(struct gxspi_flash *flash) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_read(struct gxspi_flash *flash, u32 offset, u8 *buf, u32 len) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_get_lock(struct gxspi_flash *flash, u8 *lock) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_write(struct gxspi_flash *flash, u32 offset, const u8 *buf, u32 len) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_lock(struct gxspi_flash *flash) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_get_region_num(struct gxspi_flash *flash, u32 *num) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_set_region(struct gxspi_flash *flash, u32 region) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_get_region(struct gxspi_flash *flash, u32 *region) { return 0; }
int __attribute__((weak)) gxspi_flash_otp_get_size(struct gxspi_flash *flash, u32 *size) { return 0; }
