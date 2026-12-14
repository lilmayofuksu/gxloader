#include "../flash/spinor/spi_nor.h"
#include "flash.h"

#define SPI_TX_DUAL	0x100

#define GX_SPI_CS_MASK	0x30400
#define GX_SPI_WIDTH	0xC000
#define GX_SPI_START	(1 << 12)
#define GX_SPI_RX_DUAL	(1 << 22)
#define GX_SPI_TX_DUAL	(1 << 23)

extern int spi_register_master(struct spi_master *master);
extern int gx_gpio_setlevel(unsigned int vir, unsigned int level);

struct gx_spi_regs {
	volatile u32 cr;
	volatile u32 sr;
	volatile u32 tx;
	volatile u32 rx;
};

static int gx_spi_setup(struct spi_device *spi)
{
	struct gx_spi_regs *regs = spi->master->regs;

	regs->cr = 0x8420C002;
	spi->mode = SPI_RX_DUAL | SPI_TX_DUAL;

	return 0;
}

static u32 gx_spi_set_width(int width, u32 cr)
{
	switch (width) {
	case 1:
		if (cr & GX_SPI_WIDTH)
			cr &= ~GX_SPI_WIDTH;
		break;
	case 2:
		if ((cr & GX_SPI_WIDTH) != 0x4000) {
			cr &= ~GX_SPI_WIDTH;
			cr |= 0x4000;
		}
		break;
	case 3:
		if ((cr & GX_SPI_WIDTH) != 0x8000) {
			cr &= ~GX_SPI_WIDTH;
			cr |= 0x8000;
		}
		break;
	case 4:
		if ((cr & GX_SPI_WIDTH) != GX_SPI_WIDTH)
			cr |= GX_SPI_WIDTH;
		break;
	}

	return cr;
}

static void gx_spi_cleanup(struct spi_device *spi)
{
}

void gx_spi_write(struct spi_master *master, u32 data, u32 cr)
{
	struct gx_spi_regs *regs = master->regs;

	regs->tx = data;
	cr |= GX_SPI_START;
	regs->cr = cr;
	while ((regs->sr & 1) == 0)
		;
	cr &= ~GX_SPI_START;
	regs->cr = cr;
}

u32 gx_spi_read(struct spi_master *master, u32 cr)
{
	struct gx_spi_regs *regs = master->regs;

	cr |= GX_SPI_START;
	regs->cr = cr;
	while ((regs->sr & 1) == 0)
		;
	cr &= ~GX_SPI_START;
	regs->cr = cr;

	return regs->rx;
}

static void gx_spi_cs_activate(struct spi_device *spi)
{
	struct gx_spi_regs *regs = spi->master->regs;
	u32 cr;

	switch (spi->chip_select) {
	case 0:
		cr = regs->cr;
		cr &= ~(1 << 10);
		cr |= 1 << 16;
		cr |= 1 << 17;
		regs->cr = cr;
		break;
	case 1:
		regs->cr |= GX_SPI_CS_MASK;
		gx_gpio_setlevel(200, 0);
		break;
	case 2:
		regs->cr |= GX_SPI_CS_MASK;
		gx_gpio_setlevel(202, 0);
		break;
	}
}

static void gx_spi_cs_deactivate(struct spi_device *spi)
{
	struct gx_spi_regs *regs = spi->master->regs;

	switch (spi->chip_select) {
	case 0:
		regs->cr &= ~GX_SPI_CS_MASK;
		break;
	case 1:
		regs->cr &= ~GX_SPI_CS_MASK;
		gx_gpio_setlevel(200, 1);
		break;
	case 2:
		regs->cr &= ~GX_SPI_CS_MASK;
		gx_gpio_setlevel(202, 1);
		break;
	}
}

static int gx_spi_transfer(struct spi_device *spi, struct spi_message *m)
{
	struct gx_spi_regs *regs = spi->master->regs;
	struct list_head *pos;
	struct spi_transfer *t;
	const u8 *tx;
	u8 *rx;
	unsigned len, n;
	u32 cr, val;
	int status;

	if (list_empty(&m->transfers)) {
		m->status = -14;
		return -14;
	}

	gx_spi_cs_activate(spi);
	m->actual_length = 0;
	cr = ((struct gx_spi_regs *)spi->master->regs)->cr;

	list_for_each(pos, &m->transfers) {
		t = list_entry(pos, struct spi_transfer, transfer_list);
		tx = t->tx_buf;
		rx = t->rx_buf;
		len = t->len;
		if (len == 0)
			goto fail;

		if ((tx != NULL && rx != NULL) || (tx == NULL && rx == NULL))
			goto fail;

		if (tx != NULL) {
			if (t->tx_nbits == SPI_NBITS_DUAL)
				cr |= GX_SPI_TX_DUAL;
			if (len > 3)
				cr = gx_spi_set_width(4, cr);
			regs->cr = cr;
			for (n = len; n > 3; n -= 4) {
				val = tx[0] << 24 | tx[1] << 16 | tx[2] << 8 | tx[3];
				tx += 4;
				gx_spi_write(spi->master, val, cr);
			}
			len &= 3;
			if (len) {
				cr = gx_spi_set_width(1, cr);
				regs->cr = cr;
				while (len--)
					gx_spi_write(spi->master, *tx++, cr);
			}
			if (t->tx_nbits == SPI_NBITS_DUAL) {
				cr &= ~GX_SPI_TX_DUAL;
				regs->cr = cr;
			}
		} else {
			if (t->rx_nbits == SPI_NBITS_DUAL)
				cr |= GX_SPI_RX_DUAL;
			if (len > 3) {
				cr = gx_spi_set_width(4, cr);
				regs->cr = cr;
			}
			for (n = len; n > 3; n -= 4) {
				val = gx_spi_read(spi->master, cr);
				rx[0] = val >> 24;
				rx[1] = val >> 16;
				rx[2] = val >> 8;
				rx[3] = val;
				rx += 4;
			}
			len &= 3;
			if (len) {
				cr = gx_spi_set_width(1, cr);
				regs->cr = cr;
				while (len--)
					*rx++ = gx_spi_read(spi->master, cr);
			}
			if (t->rx_nbits == SPI_NBITS_DUAL) {
				cr &= ~GX_SPI_RX_DUAL;
				regs->cr = cr;
			}
		}

		m->actual_length += t->len;
	}

	status = 0;
	goto out;
fail:
	status = -14;
out:
	gx_spi_cs_deactivate(spi);
	m->status = status;

	return status;
}

static struct spi_master gx_spi_master = {
	.bus_num	= 0,
	.num_chipselect	= 3,
	.setup		= gx_spi_setup,
	.transfer	= gx_spi_transfer,
	.cleanup	= gx_spi_cleanup,
	.regs		= (void *)0xA0302000,
};

void spinor_register(void)
{
	spi_register_master(&gx_spi_master);
}

static int gx_spi_flash_get_info(int what)
{
	return spi_flash_get_info(what);
}

static void gx_spi_flash_erase(unsigned int addr, unsigned int len)
{
	spi_flash_erase(addr, len);
}

static void gx_spi_flash_chiperase(void)
{
	spi_flash_erase_chip();
}

static int gx_spi_flash_init(int cs)
{
	spi_nor_protect_init();
	return spi_flash_probe(0, cs, 0, 0);
}

struct flash_op gxflash_spi_ops = {
	.init			= gx_spi_flash_init,
	.readdata		= spi_flash_read,
	.chiperase		= gx_spi_flash_chiperase,
	.erasedata		= gx_spi_flash_erase,
	.eraseblock		= gx_spi_flash_erase,
	.pageprogram		= spi_flash_write,
	.reserved1		= spi_flash_wait_ready,
	.calcblockrange		= spi_flash_sector_range,
	.get_name		= spi_flash_get_name,
	.get_info		= gx_spi_flash_get_info,
	.getsize		= (void *)spi_flash_get_protect_type,
	.write_protect_mode	= (void *)spi_flash_calc_range,
	.write_protect_lock	= spi_flash_lock,
	.write_protect_unlock	= spi_flash_unlock,
	.write_protect_status	= spi_flash_lock_status_set,
	.reserved2		= spi_flash_lock_status_get,
	.otp_lock		= spi_flash_otp_lock,
	.otp_status		= spi_flash_otp_get_lock,
	.otp_erase		= spi_flash_otp_erase,
	.otp_write		= (void *)spi_flash_otp_write,
	.otp_read		= spi_flash_otp_read,
	.otp_get_region		= spi_flash_otp_get_region_num,
	.reserved3		= spi_flash_otp_get_region,
	.reserved4		= spi_flash_otp_get_size,
	.otp_set_region		= spi_flash_otp_set_region,
};
