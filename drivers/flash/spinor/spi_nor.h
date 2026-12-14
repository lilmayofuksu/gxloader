#ifndef __SPI_NOR_H
#define __SPI_NOR_H

#include "stdio.h"
#include "string.h"
#include "types.h"
#include <linux/list.h>

struct spi_device;
struct spi_message;

struct spi_master {
	int bus_num;
	unsigned int num_chipselect;
	int (*setup)(struct spi_device *spi);
	int (*transfer)(struct spi_device *spi, struct spi_message *mesg);
	void (*cleanup)(struct spi_device *spi);
	void *regs;
	void *priv;
	struct list_head list;
};

struct spi_device {
	struct spi_master *master;
	u32 max_speed_hz;
	u8 chip_select;
	u8 bits_per_word;
	u16 mode;
	void *controller_data;
	struct list_head list;
};

#define SPI_RX_DUAL	0x400

struct spi_board_dev {
	int bus_num;
	struct spi_device spi;
};

int spi_register_device(struct spi_board_dev *dev);

struct spi_transfer {
	const void *tx_buf;
	void *rx_buf;
	unsigned len;
	unsigned cs_change:1;
	unsigned tx_nbits:3;
	unsigned rx_nbits:3;
	u8 bits_per_word;
	u16 delay_usecs;
	u32 speed_hz;
	void *priv;
	struct list_head transfer_list;
};

#define SPI_NBITS_DUAL	2

struct spi_message {
	struct list_head transfers;
	struct spi_device *spi;
	unsigned is_dma_mapped:1;
	void (*complete)(void *context);
	void *context;
	unsigned actual_length;
	int status;
	struct list_head queue;
	void *state;
};

static inline __attribute__((always_inline)) void spi_message_init(struct spi_message *m)
{
	memset(m, 0, sizeof *m);
	INIT_LIST_HEAD(&m->transfers);
}

static inline __attribute__((always_inline)) void spi_message_add_tail(struct spi_transfer *t, struct spi_message *m)
{
	list_add_tail(&t->transfer_list, &m->transfers);
}

static inline __attribute__((always_inline)) int spi_sync(struct spi_device *spi, struct spi_message *message)
{
	message->spi = spi;
	return spi->master->transfer(spi, message);
}

static inline __attribute__((always_inline)) int spi_write(struct spi_device *spi, const void *buf, size_t len)
{
	struct spi_transfer t = {
		.tx_buf = buf,
		.len    = len,
	};
	struct spi_message m;

	spi_message_init(&m);
	spi_message_add_tail(&t, &m);
	return spi_sync(spi, &m);
}

int spi_write_then_read(struct spi_device *spi, const u8 *txbuf, unsigned n_tx,
			u8 *rxbuf, unsigned n_rx);

static inline __attribute__((always_inline)) int write_enable(struct spi_device *spi)
{
	u8 code = 0x06;

	return spi_write(spi, &code, 1);
}

struct gxspi_protect_range {
	u8 sr1_val;
	u8 sr1_mask;
	u8 sr2_val;
	u8 sr2_mask;
	u32 addr;
	u32 len;
};

struct gxspi_protect_table {
	struct gxspi_protect_range *range;
	int count;
};

struct gxspi_otp_info {
	u32 start;
	u32 region_size;
	u32 total_size;
	u32 region_num;
	u32 flags;
};

#define SPI_NOR_DUAL_READ	0x20

struct gxspi_flash_info {
	char *name;
	u32 jedec_id;
	u32 size;
	u32 flags;
	int (*match)(struct spi_device *spi, u32 jedec_id, int markid);
	int markid;
	struct gxspi_protect_table *protect;
	struct gxspi_otp_info *otp;
};

struct gxspi_flash {
	u8 addr_width;
	int protect;
	int match;
	u32 size;
	struct gxspi_flash_info *info;
	struct spi_device *spi;
	u8 command[8];
};

static inline int m25p_cmdsz(struct gxspi_flash *flash)
{
	return 1 + flash->addr_width;
}

u8 spi_nor_read_sr(struct spi_device *spi);
void spi_nor_wait_till_ready(struct spi_device *spi);
int spi_nor_read_fr(struct spi_device *spi, u8 *val);
u8 spi_nor_read_sr2(struct spi_device *spi);
u8 spi_nor_read_cr(struct spi_device *spi);
void spi_nor_addr2cmd(struct gxspi_flash *flash, u32 addr, u8 *cmd);
int spi_nor_write_fr(struct spi_device *spi, u8 val);
int spi_nor_write_sr(struct spi_device *spi, u8 *buf, int len, int reg);
int spi_nor_read_jedec(struct spi_device *spi, u32 *jedec);
int spi_nor_get_info(struct gxspi_flash *flash, int what);
int spi_nor_set_4byte(struct gxspi_flash *flash);
int spi_nor_scan(struct gxspi_flash *flash);

int spi_nor_erase_chip(struct spi_device *spi);
void spi_nor_erase_sector(struct gxspi_flash *flash, u32 offset);
int spi_nor_write(struct gxspi_flash *flash, u32 to, const u8 *buf, u32 len);
int spi_nor_read_normal(struct gxspi_flash *flash, u32 from, u8 *buf, u32 len);
int spi_nor_read_dual(struct gxspi_flash *flash, u32 from, u8 *buf, u32 len);
int spi_nor_read(struct gxspi_flash *flash, u32 from, u8 *buf, u32 len);
int spi_nor_erase(struct gxspi_flash *flash, u32 addr, u32 len);
int spi_nor_get_protect_type(struct gxspi_flash *flash);
int spi_nor_lock_status_set(struct gxspi_flash *flash);
int spi_nor_lock_status_get(struct gxspi_flash *flash, int *status);
void spi_nor_sector_range(struct gxspi_flash *flash, u32 addr, u32 len, u32 *start, u32 *end);

void gxspi_flash_wait_ready(struct spi_device *spi);
u32 gxspi_flash_calc_range(struct gxspi_flash *flash, u32 *len);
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

void spi_nor_protect_init(void);
int spi_flash_probe(int bus_num, int cs, u32 max_hz, int mode);
int spi_flash_read(u32 addr, u8 *buf, u32 len);
int spi_flash_write(u32 addr, u8 *buf, u32 len);
int spi_flash_erase_chip(void);
int spi_flash_erase(u32 addr, u32 len);
void spi_flash_wait_ready(void);
char *spi_flash_get_name(void);
int spi_flash_get_info(int what);
int spi_flash_get_protect_type(void);
int spi_flash_calc_range(u32 *len);
int spi_flash_lock(u32 len);
int spi_flash_unlock(void);
int spi_flash_lock_status_set(void);
int spi_flash_lock_status_get(int *status);
void spi_flash_sector_range(u32 addr, u32 len, u32 *start, u32 *end);
int spi_flash_otp_get_lock(u8 *lock);
int spi_flash_otp_lock(void);
int spi_flash_otp_read(u32 addr, u8 *buf, u32 len);
int spi_flash_otp_write(u32 addr, const u8 *buf, u32 len);
int spi_flash_otp_erase(void);
int spi_flash_otp_get_region_num(u32 *num);
int spi_flash_otp_set_region(u32 region);
int spi_flash_otp_get_region(u32 *region);
int spi_flash_otp_get_size(u32 *size);

#endif
