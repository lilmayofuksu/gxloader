#include "spi_nor.h"

void __attribute__((weak)) gxspi_flash_wait_ready(struct spi_device *spi) { }
