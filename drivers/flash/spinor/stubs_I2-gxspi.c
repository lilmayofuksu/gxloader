#include "spi_nor.h"

int __attribute__((weak)) spi_write_then_read(struct spi_device *spi, const u8 *txbuf,
		unsigned n_tx, u8 *rxbuf, unsigned n_rx) { return 0; }
u8 __attribute__((weak)) spi_nor_read_sr(struct spi_device *spi) { return 0; }
void __attribute__((weak)) spi_nor_wait_till_ready(struct spi_device *spi) { }
int __attribute__((weak)) spi_nor_read_fr(struct spi_device *spi, u8 *val) { return 0; }
u8 __attribute__((weak)) spi_nor_read_sr2(struct spi_device *spi) { return 0; }
u8 __attribute__((weak)) spi_nor_read_cr(struct spi_device *spi) { return 0; }
void __attribute__((weak)) spi_nor_addr2cmd(struct gxspi_flash *flash, u32 addr, u8 *cmd) { }
int __attribute__((weak)) spi_nor_write_fr(struct spi_device *spi, u8 val) { return 0; }
int __attribute__((weak)) spi_nor_write_sr(struct spi_device *spi, u8 *buf, int len, int reg) { return 0; }
