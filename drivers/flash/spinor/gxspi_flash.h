#ifndef __GXSPI_FLASH_H
#define __GXSPI_FLASH_H

#include "spi_nor.h"

int gxspi_flash_otp_mode(struct gxspi_flash *flash, int enable);
int gxspi_flash_calc_range(struct gxspi_flash *flash, u32 *len);
int spi_nor_write_protect_lock(struct gxspi_flash *flash, u32 protect_len);
int gxspi_flash_otp_erase(struct gxspi_flash *flash);
int gxspi_flash_otp_write(struct gxspi_flash *flash, u32 offset, const u8 *buf, u32 len);
int gxspi_flash_otp_get_region_num(struct gxspi_flash *flash, u32 *num);
int gxspi_flash_otp_set_region(struct gxspi_flash *flash, u32 region);
int gxspi_flash_otp_get_region(struct gxspi_flash *flash, u32 *region);
int gxspi_flash_otp_lock(struct gxspi_flash *flash);
int gxspi_flash_otp_read(struct gxspi_flash *flash, u32 offset, u8 *buf, u32 len);
int gxspi_flash_otp_get_lock(struct gxspi_flash *flash, u8 *lock);
int gxspi_flash_otp_get_size(struct gxspi_flash *flash, u32 *size);

#endif
