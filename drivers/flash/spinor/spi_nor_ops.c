#include "spi_nor.h"

int spi_nor_erase_chip(struct spi_device *spi)
{
	u8 code;

	spi_nor_wait_till_ready(spi);
	write_enable(spi);

	code = 0xc7;
	spi_write(spi, &code, 1);

	spi_nor_wait_till_ready(spi);

	code = 0x04;
	spi_write(spi, &code, 1);

	return 0;
}

void spi_nor_erase_sector(struct gxspi_flash *flash, u32 offset)
{
	spi_nor_wait_till_ready(flash->spi);
	write_enable(flash->spi);

	flash->command[0] = 0xd8;
	spi_nor_addr2cmd(flash, offset, flash->command);

	spi_write(flash->spi, flash->command, flash->addr_width + 1);
}

int spi_nor_write(struct gxspi_flash *flash, u32 to, const u8 *buf, u32 len)
{
	struct spi_device *spi = flash->spi;
	u32 page_offset, page_size;
	struct spi_transfer t[2];
	struct spi_message m;
	int retlen = 0;

	if (!len)
		return 0;

	if (to + len > flash->size)
		return -22;

	spi_message_init(&m);
	memset(t, 0, sizeof t);

	t[0].tx_buf = flash->command;
	t[0].len = flash->addr_width + 1;
	spi_message_add_tail(&t[0], &m);

	t[1].tx_buf = buf;
	spi_message_add_tail(&t[1], &m);

	spi_nor_wait_till_ready(spi);
	write_enable(spi);

	flash->command[0] = 0x02;
	spi_nor_addr2cmd(flash, to, flash->command);

	page_offset = to & (256 - 1);

	if (page_offset + len <= 256) {
		t[1].len = len;
		spi_sync(spi, &m);
		retlen = m.actual_length - m25p_cmdsz(flash);
	} else {
		u32 i;

		page_size = 256 - page_offset;
		t[1].len = page_size;
		spi_sync(spi, &m);
		retlen = m.actual_length - m25p_cmdsz(flash);

		for (i = page_size; i < len; i += page_size) {
			page_size = len - i;
			if (page_size > 256)
				page_size = 256;

			spi_nor_addr2cmd(flash, to + i, flash->command);

			t[1].tx_buf = buf + i;
			t[1].len = page_size;

			spi_nor_wait_till_ready(spi);
			write_enable(spi);

			spi_sync(spi, &m);

			if (retlen)
				retlen += m.actual_length - m25p_cmdsz(flash);
		}
	}

	return retlen;
}

int spi_nor_read_normal(struct gxspi_flash *flash, u32 from, u8 *buf, u32 len)
{
	struct spi_device *spi = flash->spi;
	struct spi_transfer t[2];
	struct spi_message m;

	if (!len)
		return 0;

	if (from + len > flash->size)
		return -22;

	spi_message_init(&m);
	memset(t, 0, sizeof t);

	t[0].tx_buf = flash->command;
	t[0].len = flash->addr_width + 1;
	spi_message_add_tail(&t[0], &m);

	t[1].rx_buf = buf;
	t[1].len = len;
	spi_message_add_tail(&t[1], &m);

	spi_nor_wait_till_ready(spi);

	flash->command[0] = 0x03;
	spi_nor_addr2cmd(flash, from, flash->command);

	spi_sync(spi, &m);

	return m.actual_length - m25p_cmdsz(flash);
}

int spi_nor_read_dual(struct gxspi_flash *flash, u32 from, u8 *buf, u32 len)
{
	struct spi_device *spi = flash->spi;
	struct spi_transfer t[2];
	struct spi_message m;

	if (!len)
		return 0;

	if (from + len > flash->size)
		return -22;

	spi_message_init(&m);
	memset(t, 0, sizeof t);

	t[0].tx_buf = flash->command;
	t[0].len = flash->addr_width + 2;
	spi_message_add_tail(&t[0], &m);

	t[1].rx_buf = buf;
	t[1].len = len;
	t[1].rx_nbits = SPI_NBITS_DUAL;
	spi_message_add_tail(&t[1], &m);

	spi_nor_wait_till_ready(spi);

	memset(flash->command, 0, 6);
	flash->command[0] = 0x3b;
	spi_nor_addr2cmd(flash, from, flash->command);

	spi_sync(spi, &m);

	return m.actual_length - m25p_cmdsz(flash) - 1;
}

int spi_nor_read(struct gxspi_flash *flash, u32 from, u8 *buf, u32 len)
{
	int ret, l;

	if ((flash->info->flags & SPI_NOR_DUAL_READ) && (flash->spi->mode & SPI_RX_DUAL)) {
		ret = 0;
		l = len & ~3;
		if (l > 20) {
			ret = spi_nor_read_dual(flash, from, buf, l);
			from += l;
			buf += l;
			len -= l;
		}
		if (len)
			return spi_nor_read_normal(flash, from, buf, len);
		return ret;
	}

	return spi_nor_read_normal(flash, from, buf, len);
}

int spi_nor_erase(struct gxspi_flash *flash, u32 addr, u32 len)
{
	u32 end;

	if (addr >= flash->size)
		return -22;

	end = addr + len;
	addr = addr / 0x10000 * 0x10000;
	if (end > flash->size)
		end = flash->size;
	len = end - addr;

	while (len) {
		if (len < 0x10000) {
			spi_nor_erase_sector(flash, addr);
			return 0;
		}
		spi_nor_erase_sector(flash, addr);
		len -= 0x10000;
		if (!len)
			break;
		addr += 0x10000;
	}

	return 0;
}

int spi_nor_get_protect_type(struct gxspi_flash *flash)
{
	struct gxspi_protect_table *p = flash->info->protect;

	if (!p || !p->range)
		return -1;

	return (u8)p->range->addr;
}

int spi_nor_lock_status_set(struct gxspi_flash *flash)
{
	struct spi_device *spi = flash->spi;
	u32 id = flash->info->jedec_id;
	u8 sr[2];

	spi_nor_wait_till_ready(spi);

	switch (id >> 16) {
	case 0xef:
		sr[1] = spi_nor_read_sr2(spi) | 0x01;
		spi_nor_write_sr(spi, &sr[1], 1, 2);
		return 0;
	default:
		printf("sflash lock status switch default, please check.\n");
		return -1;
	}
}

int spi_nor_lock_status_get(struct gxspi_flash *flash, int *status)
{
	struct spi_device *spi = flash->spi;
	u32 id = flash->info->jedec_id;

	spi_nor_wait_till_ready(spi);

	switch (id >> 16) {
	case 0xef:
		*status = spi_nor_read_sr2(spi) & 0x01;
		return 0;
	default:
		printf("sflash lock status switch default, please check.\n");
		return -1;
	}
}

void spi_nor_sector_range(struct gxspi_flash *flash, u32 addr, u32 len, u32 *start, u32 *end)
{
	u32 s, i, n;

	n = flash->size >> 16;
	*start = 0;
	if (!n)
		return;
	i = 0;
	s = 0;
	while (1) {
		if (addr >= s && addr < s + 0x10000) {
			*start = s;
			break;
		}
		if (++i >= n)
			return;
		s += 0x10000;
	}

	addr = addr - 1 + len;
	n = flash->size >> 16;
	*end = 0;
	for (i = 0, s = 0; i < n; i++) {
		s += 0x10000;
		if (addr >= s - 0x10000 && addr < s) {
			*end = s;
			return;
		}
	}
}
