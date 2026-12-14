#include "spi_nor.h"

struct gxspi_flash_info __attribute__((weak)) spi_nor_ids[1];
int __attribute__((weak)) spi_nor_ids_count;

int __attribute__((weak)) spi_write_then_read(struct spi_device *spi, const u8 *txbuf,
		unsigned n_tx, u8 *rxbuf, unsigned n_rx) { return 0; }
