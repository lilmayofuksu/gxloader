#include "gxspi_flash.h"

void gxspi_flash_wait_ready(struct spi_device *spi)
{
	spi_nor_wait_till_ready(spi);
}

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

static inline int gxspi_flash_find_range(struct gxspi_protect_table *pt, u8 *sr, u32 *len)
{
	struct gxspi_protect_range r;
	u32 val = -1;
	u32 i;

	for (i = 0; i < pt->count; i++) {
		r = pt->range[i];
		if ((sr[0] & r.sr1_mask) == r.sr1_val && (sr[1] & r.sr2_mask) == r.sr2_val) {
			val = r.len;
			break;
		}
	}

	*len = val;
	return val == -1 ? -1 : 0;
}

u32 gxspi_flash_calc_range(struct gxspi_flash *flash, u32 *len)
{
	union {
		struct gxspi_protect_table *pt;
		u32 addr;
	} protect;
	struct gxspi_protect_table *pt;
	struct spi_device *spi;
	u32 jedec;
	u8 sr[2];
	u8 cmd[2];

	*len = 0;
	sr[0] = 0;
	sr[1] = 0;
	spi = flash->spi;

	/* Tested as an integer on purpose, a pointer test lays the branch out unlike gen. */
	protect.pt = flash->info->protect;
	if (!protect.addr || !protect.pt->range)
		goto err;

	spi_nor_wait_till_ready(spi);

	jedec = flash->info->jedec_id;
	switch (jedec >> 16) {
	default:
		printf("gxspi_flash_calc_range switch default, please check.\n");
		break;
	case 0x1c:
	case 0x20:
	case 0x7f:
	case 0x8c:
		sr[0] = spi_nor_read_sr(spi);
		if (jedec == 0x1c6017 || jedec == 0x1c6018 || jedec == 0x1c7016 || jedec == 0x1c7017
		    || jedec == 0x207017 || jedec == 0x207018) {
			gxspi_flash_otp_mode(flash, 1);
			sr[1] = spi_nor_read_sr(spi);
			gxspi_flash_otp_mode(flash, 0);
		} else if (jedec == 0x204015 || jedec == 0x204016 || jedec == 0x204018) {
			goto read_sr2;
		} else if (jedec == 0x206017 || jedec == 0x206018) {
			spi_nor_read_fr(spi, &sr[1]);
		}
		break;
	case 0x9d:
		sr[0] = spi_nor_read_sr(spi);
		pt = flash->info->protect;
		if (pt->count > 0 && pt->range[0].sr2_mask) {
			cmd[0] = 0x48;
			write_enable(spi);
			spi_write_then_read(spi, cmd, 1, &sr[1], 1);
		}
		break;
	case 0xc2:
		sr[0] = spi_nor_read_sr(spi);
		pt = flash->info->protect;
		if (pt->count > 0 && pt->range[0].sr2_mask)
			sr[1] = spi_nor_read_cr(spi);
		break;
	case 0x01:
	case 0x0b:
	case 0x5e:
	case 0x68:
	case 0x85:
	case 0xa1:
	case 0xba:
	case 0xc8:
	case 0xe0:
	case 0xef:
	case 0xf8:
		sr[0] = spi_nor_read_sr(spi);
read_sr2:
		sr[1] = spi_nor_read_sr2(spi);
		break;
	}

	return gxspi_flash_find_range(flash->info->protect, sr, len);

err:
	*len = -1;
	return -1;
}

int spi_nor_write_protect_lock(struct gxspi_flash *flash, u32 protect_len)
{
	struct gxspi_protect_table *pt;
	struct gxspi_protect_range *range;
	struct spi_device *spi;
	u8 v1 = 0, v2 = 0, m1 = 0, m2 = 0;
	u8 sr[2] = { 0, 0 };
	u8 fr[3] = { 0 };
	u32 jedec, len, size, i;
	int count, ret;

	spi = flash->spi;
	jedec = flash->info->jedec_id;
	size = flash->size;

	if (protect_len > size) {
		printf("ERROR: protect_len > flashsize\n");
		return -1;
	}

	pt = flash->info->protect;
	if (pt == NULL || pt->range == NULL) {
		if (protect_len == 0)
			return 0;
		return -1;
	}

	spi_nor_wait_till_ready(spi);

	pt = flash->info->protect;
	range = pt->range;
	count = pt->count;
	if ((u8)range[0].addr == 1) {
		for (i = 0; i < count && protect_len >= range[i].len; i++) {
			v1 = range[i].sr1_val;
			v2 = range[i].sr2_val;
			m1 = range[i].sr1_mask;
			m2 = range[i].sr2_mask;
		}
	} else if ((u8)range[0].addr == 2) {
		printf("warning: this flash write protect only support top, please confirm!\n");
		for (i = 0; i < count && protect_len >= size + 1 - range[i].len; i++) {
			v1 = range[i].sr1_val;
			v2 = range[i].sr2_val;
			m1 = range[i].sr1_mask;
			m2 = range[i].sr2_mask;
		}
	} else {
		return -1;
	}

	switch (jedec >> 16) {
	case 0x1c:
	case 0x20:
	case 0x7f:
	case 0x8c:
		if (jedec == 0x207018) {
			gxspi_flash_otp_mode(flash, 1);
			sr[1] = spi_nor_read_sr(spi);
			gxspi_flash_otp_mode(flash, 0);
			if (sr[1] & 0x08) {
				printf("ERROR: xm25qh128a BT(OTP) bit was set\n");
				return -1;
			}
		}
		sr[0] = spi_nor_read_sr(spi);
		sr[0] = (sr[0] & ~m1) | v1;
		spi_nor_write_sr(spi, sr, 1, 1);
		spi_nor_wait_till_ready(spi);
		if (jedec == 0x1c6017 || jedec == 0x1c6018 || jedec == 0x1c7016 || jedec == 0x1c7017
		    || jedec == 0x207017 || jedec == 0x207018) {
			gxspi_flash_otp_mode(flash, 1);
			sr[1] = (spi_nor_read_sr(spi) & ~m2) | v2;
			spi_nor_write_sr(spi, &sr[1], 1, 1);
			gxspi_flash_otp_mode(flash, 0);
		} else {
			sr[1] = (spi_nor_read_sr2(spi) & ~m2) | v2;
			if (jedec == 0x204015 || jedec == 0x204016 || jedec == 0x204018)
				spi_nor_write_sr(spi, &sr[1], 1, 2);
			else if (jedec == 0x206017 || jedec == 0x206018)
				spi_nor_write_fr(spi, sr[1]);
		}
		break;
	case 0x01:
	case 0x0b:
	case 0xba:
	case 0xe0:
		sr[0] = (spi_nor_read_sr(spi) & ~m1) | v1;
		sr[1] = (spi_nor_read_sr2(spi) & ~m2) | v2;
		spi_nor_write_sr(spi, sr, 2, 1);
		break;
	case 0x5e:
	case 0x68:
	case 0x85:
	case 0xa1:
	case 0xef:
		if (m1) {
			sr[0] = (spi_nor_read_sr(spi) & ~m1) | v1;
			spi_nor_write_sr(spi, sr, 1, 1);
			spi_nor_wait_till_ready(spi);
		}
		if (m2) {
			sr[1] = (spi_nor_read_sr2(spi) & ~m2) | v2;
			spi_nor_wait_till_ready(spi);
			spi_nor_write_sr(spi, &sr[1], 1, 2);
		}
		break;
	case 0x9d:
		sr[0] = (spi_nor_read_sr(spi) & ~m1) | v1;
		spi_nor_write_sr(spi, sr, 1, 1);
		spi_nor_wait_till_ready(spi);
		if (m2) {
			fr[0] = 0x48;
			fr[2] = 0x42;
			write_enable(spi);
			spi_write_then_read(spi, &fr[0], 1, &fr[1], 1);
			fr[1] = (fr[1] & ~m2) | v2;
			spi_write(spi, fr, 2);
		}
		break;
	case 0xc2:
		sr[0] = (spi_nor_read_sr(spi) & ~m1) | v1;
		if (m2) {
			sr[1] = (spi_nor_read_cr(spi) & ~m2) | v2;
			spi_nor_write_sr(spi, sr, 2, 1);
		} else {
			spi_nor_write_sr(spi, sr, 1, 1);
		}
		break;
	case 0xc8:
		sr[0] = (spi_nor_read_sr(spi) & ~m1) | v1;
		sr[1] = (spi_nor_read_sr2(spi) & ~m2) | v2;
		spi_nor_write_sr(spi, sr, 1, 1);
		spi_nor_wait_till_ready(spi);
		spi_nor_write_sr(spi, sr, 2, 1);
		spi_nor_wait_till_ready(spi);
		spi_nor_write_sr(spi, &sr[1], 1, 2);
		break;
	case 0xf8:
		sr[0] = (spi_nor_read_sr(spi) & ~m1) | v1;
		sr[1] = (spi_nor_read_sr2(spi) & ~m2) | v2;
		spi_nor_write_sr(spi, &sr[1], 1, 1);
		break;
	default:
		printf("sflash_lock switch default, please check.\n");
		break;
	}

	spi_nor_wait_till_ready(spi);
	ret = gxspi_flash_calc_range(flash, &len);
	if (ret == -1) {
		printf("get protect status error: [%s : %d] !\n", __func__, 1126);
		return -1;
	}

	printf("protect len: 0x%x\n", len);
	return 0;
}

int gxspi_flash_otp_erase(struct gxspi_flash *flash)
{
	struct spi_device *spi = flash->spi;
	struct gxspi_otp_info *otp = flash->info->otp;
	u32 start, size, flags;
	int id;

	if (otp == NULL)
		return -1;

	flags = otp->flags;
	start = otp->start;
	size = otp->region_size;

	id = flash->info->jedec_id;
	switch (id >> 16) {
	case 0x1c:
	case 0x20:
		if (id == 0x204015 || id == 0x204016 || id == 0x204018)
			flash->command[0] = 0x44;
		else if (id == 0x206017 || id == 0x206018)
			flash->command[0] = 0x64;
		else
			flash->command[0] = 0x20;
		break;
	case 0x0b:
	case 0x5e:
	case 0x68:
	case 0x85:
	case 0xa1:
	case 0xc8:
	case 0xe0:
	case 0xef:
		flash->command[0] = 0x44;
		break;
	case 0x9d:
		flash->command[0] = 0x64;
		break;
	default:
		return -1;
	}

	spi_nor_wait_till_ready(spi);
	write_enable(spi);
	gxspi_flash_otp_mode(flash, 1);
	spi_nor_addr2cmd(flash, (flags & 7) * size + start, flash->command);
	spi_write(spi, flash->command, flash->addr_width + 1);
	spi_nor_wait_till_ready(spi);
	gxspi_flash_otp_mode(flash, 0);

	return 0;
}

int gxspi_flash_otp_write(struct gxspi_flash *flash, u32 offset, const u8 *buf, u32 len)
{
	struct spi_device *spi = flash->spi;
	struct gxspi_otp_info *otp = flash->info->otp;
	u32 page_offset, page_size, addr, flags;
	struct spi_transfer t[2];
	struct spi_message m;
	u32 retlen = 0;
	u8 opcode;
	int id;

	if (otp == NULL)
		return -1;

	flags = otp->flags;
	if (!len)
		return 0;

	if (offset + len > otp->total_size)
		return -22;

	addr = otp->start;
	page_size = otp->region_size;

	id = flash->info->jedec_id;
	switch (id >> 16) {
	case 0x1c:
	case 0x20:
	case 0xc2:
	case 0xf8:
		if (id == 0x204015 || id == 0x204016 || id == 0x204018)
			opcode = 0x42;
		else if (id == 0x206017 || id == 0x206018)
			opcode = 0x62;
		else
			opcode = 0x02;
		break;
	case 0x0b:
	case 0x5e:
	case 0x68:
	case 0x85:
	case 0xa1:
	case 0xc8:
	case 0xe0:
	case 0xef:
		opcode = 0x42;
		break;
	case 0x7f:
		opcode = 0xb1;
		break;
	case 0x9d:
		opcode = 0x62;
		break;
	default:
		return -1;
	}

	addr = (flags & 7) * page_size + addr + offset;

	spi_message_init(&m);
	memset(t, 0, sizeof t);

	t[0].tx_buf = flash->command;
	t[0].len = flash->addr_width + 1;
	spi_message_add_tail(&t[0], &m);

	t[1].tx_buf = buf;
	spi_message_add_tail(&t[1], &m);

	spi_nor_wait_till_ready(spi);
	gxspi_flash_otp_mode(flash, 1);
	write_enable(spi);

	flash->command[0] = opcode;
	spi_nor_addr2cmd(flash, addr, flash->command);

	page_offset = addr & (256 - 1);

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

			spi_nor_addr2cmd(flash, addr + i, flash->command);

			t[1].tx_buf = buf + i;
			t[1].len = page_size;

			spi_nor_wait_till_ready(spi);
			write_enable(spi);

			spi_sync(spi, &m);

			if (retlen)
				retlen += m.actual_length - m25p_cmdsz(flash);
		}
	}

	spi_nor_wait_till_ready(spi);
	gxspi_flash_otp_mode(flash, 0);

	return retlen;
}

int gxspi_flash_otp_lock(struct gxspi_flash *flash)
{
	struct spi_device *spi = flash->spi;
	struct gxspi_otp_info *otp = flash->info->otp;
	u32 region;
	u8 buf[3];
	u8 bit;
	int id;

	if (otp == NULL)
		return -1;

	region = otp->flags & 7;
	spi_nor_wait_till_ready(spi);

	id = flash->info->jedec_id;
	switch (id >> 16) {
	case 0x1c:
	case 0x20:
		if (id == 0x204015 || id == 0x204016 || id == 0x204018)
			goto lock_sr2;
		if (id == 0x206017 || id == 0x206018) {
			spi_nor_read_fr(spi, &buf[1]);
			buf[1] |= 1 << (region + 4);
			spi_nor_write_fr(spi, buf[1]);
			return 0;
		}
		gxspi_flash_otp_mode(flash, 1);
		buf[0] = spi_nor_read_sr(spi) | 0x80;
		spi_nor_write_sr(spi, buf, 1, 1);
		spi_nor_wait_till_ready(spi);
		gxspi_flash_otp_mode(flash, 0);
		return 0;
	case 0x85:
lock_sr2:
		buf[1] = spi_nor_read_sr2(spi) | (1 << (region + 3));
		spi_nor_write_sr(spi, &buf[1], 1, 2);
		return 0;
	case 0x5e:
	case 0xe0:
	case 0xef:
		buf[0] = spi_nor_read_sr(spi);
		buf[1] = spi_nor_read_sr2(spi) | (1 << (region + 3));
		spi_nor_write_sr(spi, buf, 2, 1);
		return 0;
	case 0x68:
	case 0xc8:
		if (id == 0xc84015 || (id == 0xc84018 && flash->info->markid == 5))
			bit = 4;
		else
			bit = 1 << (region + 3);
		buf[1] = spi_nor_read_sr2(spi) | bit;
		spi_nor_write_sr(spi, &buf[1], 1, 2);
		return 0;
	case 0xc2:
	case 0xf8:
		buf[0] = 0x2f;
		write_enable(spi);
		spi_write(spi, buf, 1);
		return 0;
	case 0x7f:
		buf[0] = 0;
		if (id == 0x7f9d46) {
			flash->info->otp->total_size = 65;
			gxspi_flash_otp_write(flash, 64, buf, 1);
			flash->info->otp->total_size = 64;
		}
		return 0;
	case 0x9d:
		buf[0] = 0x42;
		buf[2] = 0x48;
		write_enable(spi);
		spi_write_then_read(spi, &buf[2], 1, &buf[1], 1);
		buf[1] |= 1 << (region + 4);
		spi_write(spi, buf, 2);
		return 0;
	case 0x0b:
	case 0xa1:
		buf[0] = spi_nor_read_sr(spi);
		buf[1] = spi_nor_read_sr2(spi);
		id = flash->info->jedec_id;
		if (id == 0xb4016 || id == 0xb4017 || id == 0xa12816 || id == 0xa14017 || id == 0xa14018)
			buf[1] |= 4;
		else if (id == 0xb4018)
			buf[1] |= 0xc;
		else
			buf[1] |= 1 << (region + 2);
		spi_nor_write_sr(spi, buf, 2, 1);
		return 0;
	default:
		return -1;
	}
}

int gxspi_flash_otp_read(struct gxspi_flash *flash, u32 offset, u8 *buf, u32 len)
{
	struct spi_device *spi = flash->spi;
	struct gxspi_otp_info *otp = flash->info->otp;
	u8 opcode;
	u32 page_size, addr, flags, dummy;
	struct spi_transfer t[2];
	struct spi_message m;
	int id;

	if (otp == NULL)
		return -1;

	flags = otp->flags;
	if (!len)
		return 0;

	if (offset + len > otp->total_size)
		return -22;

	addr = otp->start;
	page_size = otp->region_size;

	id = flash->info->jedec_id;
	switch (id >> 16) {
	case 0x1c:
	case 0x20:
	case 0xc2:
	case 0xf8:
		if (id == 0x204015 || id == 0x204016 || id == 0x204018) {
			opcode = 0x48;
			dummy = 1;
		} else if (id == 0x206017 || id == 0x206018) {
			opcode = 0x68;
			dummy = 1;
		} else {
			opcode = 0x03;
			dummy = 0;
		}
		break;
	case 0x0b:
	case 0x5e:
	case 0x68:
	case 0x85:
	case 0xa1:
	case 0xc8:
	case 0xe0:
	case 0xef:
		opcode = 0x48;
		dummy = 1;
		break;
	case 0x7f:
		opcode = 0x4b;
		dummy = 0;
		break;
	case 0x9d:
		opcode = 0x68;
		dummy = 1;
		break;
	default:
		return -1;
	}

	spi_message_init(&m);
	memset(t, 0, sizeof t);

	t[0].tx_buf = flash->command;
	t[0].len = flash->addr_width + 1 + dummy;
	spi_message_add_tail(&t[0], &m);

	t[1].rx_buf = buf;
	t[1].len = len;
	spi_message_add_tail(&t[1], &m);

	spi_nor_wait_till_ready(spi);
	gxspi_flash_otp_mode(flash, 1);

	flash->command[0] = opcode;
	spi_nor_addr2cmd(flash, (flags & 7) * page_size + addr + offset, flash->command);

	spi_sync(spi, &m);

	spi_nor_wait_till_ready(spi);
	gxspi_flash_otp_mode(flash, 0);

	return m.actual_length - m25p_cmdsz(flash) - dummy;
}

int gxspi_flash_otp_get_lock(struct gxspi_flash *flash, u8 *lock)
{
	struct spi_device *spi = flash->spi;
	struct gxspi_otp_info *otp = flash->info->otp;
	u32 region, shift;
	u8 buf[2];
	u8 val;
	int id;

	if (otp == NULL)
		return -1;

	region = otp->flags & 7;
	spi_nor_wait_till_ready(spi);

	id = flash->info->jedec_id;
	switch (id >> 16) {
	case 0x5e:
	case 0x85:
	case 0xe0:
	case 0xef:
lock_sr2:
		val = (spi_nor_read_sr2(spi) >> (region + 3)) & 1;
		break;
	case 0x1c:
	case 0x20:
		if (id == 0x204015 || id == 0x204016 || id == 0x204018)
			goto lock_sr2;
		if (id == 0x206017 || id == 0x206018) {
			spi_nor_read_fr(spi, buf);
			val = (buf[0] >> (region + 4)) & 1;
			break;
		}
		gxspi_flash_otp_mode(flash, 1);
		buf[0] = spi_nor_read_sr(spi);
		val = buf[0] >> 7;
		spi_nor_wait_till_ready(spi);
		gxspi_flash_otp_mode(flash, 0);
		break;
	case 0x68:
	case 0xc8:
		if (id == 0xc84015 || (id == 0xc84018 && flash->info->markid == 5))
			shift = 2;
		else
			shift = region + 3;
		val = (spi_nor_read_sr2(spi) >> shift) & 1;
		break;
	case 0x0b:
	case 0xa1:
		buf[1] = spi_nor_read_sr2(spi);
		id = flash->info->jedec_id;
		if (id == 0xb4016 || id == 0xb4017 || id == 0xa12816 || id == 0xa14017 || id == 0xa14018)
			val = (buf[1] >> 2) & 1;
		else if (id == 0xb4018)
			val = ((buf[1] >> 2) & 3) == 3;
		else
			val = (buf[1] >> (region + 2)) & 1;
		break;
	case 0xc2:
	case 0xf8:
		buf[0] = 0x2b;
		spi_write_then_read(spi, &buf[0], 1, &buf[1], 1);
		val = (buf[1] >> 1) & 1;
		break;
	case 0x7f:
		val = 0;
		if (id == 0x7f9d46) {
			flash->info->otp->total_size = 65;
			gxspi_flash_otp_read(flash, 64, buf, 1);
			flash->info->otp->total_size = 64;
			val = !(buf[0] & 1);
		}
		break;
	case 0x9d:
		buf[0] = 0x48;
		spi_write_then_read(spi, &buf[0], 1, &buf[1], 1);
		val = (buf[1] >> (region + 4)) & 1;
		break;
	default:
		return -1;
	}

	*lock = val;
	return 0;
}

int gxspi_flash_otp_get_region_num(struct gxspi_flash *flash, u32 *num)
{
	struct gxspi_otp_info *otp = flash->info->otp;

	if (otp == NULL)
		return -1;

	*num = otp->region_num;
	return 0;
}

int gxspi_flash_otp_set_region(struct gxspi_flash *flash, u32 region)
{
	struct gxspi_otp_info *otp = flash->info->otp;

	if (otp == NULL || region >= otp->region_num)
		return -1;

	otp->flags = (otp->flags & ~7) | region;
	return 0;
}

int gxspi_flash_otp_get_region(struct gxspi_flash *flash, u32 *region)
{
	struct gxspi_otp_info *otp = flash->info->otp;

	if (otp == NULL)
		return -1;

	*region = otp->flags & 7;
	return 0;
}

int gxspi_flash_otp_get_size(struct gxspi_flash *flash, u32 *size)
{
	struct gxspi_otp_info *otp = flash->info->otp;

	if (otp == NULL)
		return -1;

	*size = otp->total_size;
	return 0;
}
