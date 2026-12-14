#include "gxspi_flash.h"

static inline int spi_write_cmd(struct spi_device *spi, u32 cmd)
{
	u8 code = cmd;

	return spi_write(spi, &code, 1);
}

int gxspi_flash_otp_mode(struct gxspi_flash *flash, int enable)
{
	struct spi_device *spi = flash->spi;
	int id;

	spi_nor_wait_till_ready(spi);

	id = flash->info->jedec_id;
	switch (id >> 16) {
	case 0xc2:
	case 0xef:
	case 0xf8:
		return spi_write_cmd(spi, enable ? 0xb1 : 0xc1);
	case 0x1c:
	case 0x20:
		return spi_write_cmd(spi, enable ? 0x3a : 0x04);
	}

	return 0;
}
