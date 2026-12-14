#include "spi_nor.h"

extern struct gxspi_flash_info spi_nor_ids[];
extern int spi_nor_ids_count;

u8 spi_nor_read_sr(struct spi_device *spi)
{
	int ret;
	u8 code = 0x05;
	u8 val;

	ret = spi_write_then_read(spi, &code, 1, &val, 1);
	if (ret < 0) {
		printf("error %d reading SR\n", ret);
		return ret;
	}

	return val;
}

void spi_nor_wait_till_ready(struct spi_device *spi)
{
	while (spi_nor_read_sr(spi) & 0x01)
		;
}

int spi_nor_read_fr(struct spi_device *spi, u8 *val)
{
	int ret;
	u8 code = 0x48;

	spi_nor_wait_till_ready(spi);
	ret = spi_write_then_read(spi, &code, 1, val, 1);
	if (ret < 0) {
		printf("spi bus_num=%d: error %d read function reg\n", spi->master->bus_num, ret);
		return -1;
	}

	return 0;
}

u8 spi_nor_read_sr2(struct spi_device *spi)
{
	int ret;
	u8 code = 0x35;
	u8 val;

	ret = spi_write_then_read(spi, &code, 1, &val, 1);
	if (ret < 0) {
		printf("error %d reading SR\n", ret);
		return ret;
	}

	return val;
}

u8 spi_nor_read_cr(struct spi_device *spi)
{
	int ret;
	u8 code = 0x15;
	u8 val;

	ret = spi_write_then_read(spi, &code, 1, &val, 1);
	if (ret < 0) {
		printf("error %d reading SR\n", ret);
		return ret;
	}

	return val;
}

void spi_nor_addr2cmd(struct gxspi_flash *flash, u32 addr, u8 *cmd)
{
	cmd[1] = addr >> (flash->addr_width * 8 -  8);
	cmd[2] = addr >> (flash->addr_width * 8 - 16);
	cmd[3] = addr >> (flash->addr_width * 8 - 24);
	cmd[4] = addr >> (flash->addr_width * 8 - 32);
}

int spi_nor_write_fr(struct spi_device *spi, u8 val)
{
	u8 cmd[2];

	cmd[0] = 0x42;
	cmd[1] = val;

	spi_nor_wait_till_ready(spi);
	write_enable(spi);
	spi_write(spi, cmd, 2);

	return 0;
}

int spi_nor_write_sr(struct spi_device *spi, u8 *buf, int len, int reg)
{
	u8 cmd[3];

	cmd[0] = 0;
	cmd[2] = 0;
	if (len > 2)
		return -1;

	switch (reg) {
	case 1:
		cmd[0] = 0x01;
		break;
	case 2:
		cmd[0] = 0x31;
		break;
	case 3:
		cmd[0] = 0x11;
		break;
	}

	cmd[1] = buf[0];
	if (len == 2)
		cmd[2] = buf[1];

	spi_nor_wait_till_ready(spi);
	write_enable(spi);
	spi_write(spi, cmd, len + 1);

	return 0;
}

int spi_nor_read_jedec(struct spi_device *spi, u32 *jedec)
{
	int ret;
	u8 code = 0x9f;
	u8 id[3];
	u32 val;

	ret = spi_write_then_read(spi, &code, 1, id, 3);
	if (ret < 0) {
		printf("spi bus_num=%d: error %d reading JEDEC ID\n", spi->master->bus_num, ret);
		return -1;
	}

	val = id[0];
	val = val << 8;
	val |= id[1];
	val = val << 8;
	val |= id[2];
	*jedec = val;

	return 0;
}

int spi_nor_get_info(struct gxspi_flash *flash, int what)
{
	switch (what) {
	case 0:
		return 0;
	case 1:
		return (int)flash->info->name;
	case 2:
		return flash->info->jedec_id;
	case 3:
		return flash->size;
	case 4:
	case 6:
	case 10:
		return 0x10000;
	case 5:
	case 7:
	case 11:
		return flash->size >> 16;
	case 8:
		return 0x100;
	case 9:
		return flash->size >> 8;
	case 12:
		return flash->protect;
	case 13:
		return flash->match;
	default:
		return -1;
	}
}

int spi_nor_set_4byte(struct gxspi_flash *flash)
{
	struct spi_device *spi = flash->spi;

	switch (flash->info->jedec_id >> 16) {
	case 0xc2:
	case 0xef:
		flash->command[0] = 0xb7;
		return spi_write(spi, flash->command, 1);
	default:
		flash->command[0] = 0x17;
		flash->command[1] = 0x80;
		return spi_write(spi, flash->command, 2);
	}
}

int spi_nor_scan(struct gxspi_flash *flash)
{
	struct gxspi_flash_info *info;
	u32 jedec = 0;
	int i, ret, aw;

	if (spi_nor_read_jedec(flash->spi, &jedec))
		return -1;

	for (i = 0; i < spi_nor_ids_count; i++) {
		if (spi_nor_ids[i].jedec_id != jedec)
			continue;

		if (!spi_nor_ids[i].match)
			ret = 0;
		else {
			ret = spi_nor_ids[i].match(flash->spi, spi_nor_ids[i].jedec_id,
						   spi_nor_ids[i].markid);
			if (ret == -1)
				continue;
		}

		flash->size = spi_nor_ids[i].size;
		flash->info = &spi_nor_ids[i];
		if (flash->size > 0x1000000) {
			spi_nor_set_4byte(flash);
			aw = 4;
		} else
			aw = 3;
		flash->addr_width = aw;

		if (flash->info->protect && flash->info->protect->range)
			flash->protect = 1;
		else
			flash->protect = 0;

		if (!ret)
			flash->match = 1;
		else
			flash->match = 2;
		break;
	}

	if (i == spi_nor_ids_count) {
		info = &spi_nor_ids[0];
		flash->size = info->size;
		flash->info = info;
		flash->addr_width = 3;
		flash->protect = 0;
		flash->match = 0;
		printf("[Warning]: Unsupported flash type, id: 0x%x. "
		       "The default configuration will be used\n", jedec);
	}

	printf("NOR Flash, model: %s, size: %d MB\n", flash->info->name, flash->size >> 20);

	return 0;
}
