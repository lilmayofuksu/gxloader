#include "../flash/spinor/spi_nor.h"

#define SPI_BUFSIZ	32

static struct list_head spi_device_list;
static struct list_head spi_master_list;
static u8 buf[SPI_BUFSIZ];

void driver_list_init(void)
{
	INIT_LIST_HEAD(&spi_master_list);
	INIT_LIST_HEAD(&spi_device_list);
}

int spi_register_master(struct spi_master *master)
{
	struct spi_board_dev *bi;
	struct list_head *pos;

	if (master == NULL)
		return -19;

	if (master->num_chipselect == 0 || master->bus_num < 0)
		return -22;

	list_add_tail(&master->list, &spi_master_list);

	list_for_each(pos, &spi_device_list) {
		bi = list_entry(pos, struct spi_board_dev, spi.list);
		if (bi->bus_num == master->bus_num && bi->spi.chip_select < master->num_chipselect) {
			bi->spi.master = master;
			break;
		}
	}

	return 0;
}

int spi_register_device(struct spi_board_dev *dev)
{
	struct spi_master *master;
	struct list_head *pos;

	if (dev == NULL)
		return -19;

	if (dev->bus_num < 0)
		return -22;

	list_add_tail(&dev->spi.list, &spi_device_list);

	list_for_each(pos, &spi_master_list) {
		master = list_entry(pos, struct spi_master, list);
		if (master->bus_num == dev->bus_num && dev->spi.chip_select < master->num_chipselect) {
			dev->spi.master = master;
			break;
		}
	}

	return 0;
}

int spi_write_then_read(struct spi_device *spi, const u8 *txbuf, unsigned n_tx,
			u8 *rxbuf, unsigned n_rx)
{
	int status;
	struct spi_message message;
	struct spi_transfer x[2];
	u8 *local_buf;

	if (n_tx + n_rx > SPI_BUFSIZ)
		return -22;

	spi_message_init(&message);
	memset(x, 0, sizeof x);
	if (n_tx) {
		x[0].len = n_tx;
		spi_message_add_tail(&x[0], &message);
	}
	if (n_rx) {
		x[1].len = n_rx;
		spi_message_add_tail(&x[1], &message);
	}

	local_buf = buf;
	memcpy(local_buf, txbuf, n_tx);
	x[0].tx_buf = local_buf;
	x[1].rx_buf = local_buf + n_tx;

	status = spi_sync(spi, &message);
	if (status == 0)
		memcpy(rxbuf, x[1].rx_buf, n_rx);

	return status;
}
