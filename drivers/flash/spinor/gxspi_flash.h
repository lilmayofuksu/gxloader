#ifndef __GXSPI_FLASH_H
#define __GXSPI_FLASH_H

#include "spi_nor.h"

int gxspi_flash_otp_mode(struct gxspi_flash *flash, int enable);
int gxspi_flash_calc_range(struct gxspi_flash *flash, u32 *len);
int spi_nor_write_protect_lock(struct gxspi_flash *flash, u32 protect_len);
int gxspi_flash_otp_erase(struct gxspi_flash *flash);

#endif
