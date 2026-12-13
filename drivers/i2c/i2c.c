#include "stdio.h"
#include "string.h"

#include "io.h"
#include "types.h"
#include "config.h"
#include "gxhwlib_registers.h"

#include "i2c.h"

#ifdef I2C_DEBUG
	#define I2C_DBG(fmt, args...)   printk(fmt, ##args)
#else
	#define I2C_DBG(fmt, args...)   ((void)0)

#endif

#ifdef CONFIG_ARCH_CKMMU_GX3201
#define MAX_I2C_DEVICES (3)
#elif defined(CONFIG_ARCH_ARM_GX3113) || defined(CONFIG_ARCH_ARM_GX3200)
#define MAX_I2C_DEVICES (2)
#else
#error "you must defined the macro"
#endif

static struct gx_i2c_device	g_gx_i2c_device[MAX_I2C_DEVICES];

#ifdef CONFIG_ARCH_CKMMU_GX3201
static struct gx31x0_i2c g_gx31x0_i2c[] = {
	{(REG_BASE_I2C1), 27000000UL, 100000UL},
	{(REG_BASE_I2C2), 27000000UL, 100000UL},
	{(REG_BASE_I2C3), 27000000UL, 100000UL},
};
#elif defined(CONFIG_ARCH_ARM_GX3113) || defined(CONFIG_ARCH_ARM_GX3200)
static struct gx31x0_i2c g_gx31x0_i2c[] = {
	{(REG_BASE_I2C1), 27000000UL, 100000UL},
	{(REG_BASE_I2C2), 27000000UL, 100000UL},
};
#else
#error "you must defined the macro"
#endif

struct gx31x0_i2c *g_gxi2c = NULL;
static int g_bLittleEndian = 1; /* default: ARM */
static struct gx_i2c_device *g_i2c_list = NULL;

/* NOTE: In USER space, you can read()/write() via i2c-device interface in NONE-RESTART mode.
   If you want RESTART mode, you MUST use iotcl by I2C_RDWR.
   Define your own character device if you're NOT using i2c-device interface.
   I2C device node: /dev/i2c-0, i2c-1, i2c-2, etc. */

static uint32_t gxi2c_waitforack(struct gx31x0_i2c *i2c)
{
	int delay  = 100000;
	uint32_t status = 0;

	while (delay-- > 0) {

		status = __raw_readl(i2c->regs + I2CON);

		/* wait for SI & ACK */
		if (status & (1 << 3)
				&& !(status & (1 << 1)))
			return 0;
	}

	return EAGAIN;
}

static uint32_t gx31x0_i2c_stop(struct gx31x0_i2c *i2c)
{
	__raw_writel(I2CON_I2EN | I2CON_STO, i2c->regs + I2CON);

	if (gxi2c_waitforack(i2c)) {

		printf("%s(): i2c send stop signal failed\n", __FUNCTION__);
		return EAGAIN;
	}

	/* need disable i2c?? */
	__raw_writel(0, i2c->regs + I2CON);

	return 0;
}

static uint32_t gx31x0_i2c_start(struct gx31x0_i2c *i2c, struct i2c_msg *msg, unsigned long direction)
{
	int trytimes = 10;
	uint16_t address  = msg->addr;

	switch (direction){

		case I2C_READ:

			address |= 1;
			break;

		case I2C_WRITE:

			address &= ~1;
			break;

		default:
			return EAGAIN;
	}

	do{
		__raw_writel(address, i2c->regs + I2DATA);

		/* start */
		__raw_writel(I2CON_I2EN | I2CON_STA, i2c->regs + I2CON);

		if (!gxi2c_waitforack(i2c))
			return 0;

	}while(trytimes-- > 0);

	printf("%s(): i2c send start signal failed\n", __func__);

	return EAGAIN;
}

static uint32_t gx31x0_i2c_read(struct gx31x0_i2c *i2c, struct i2c_msg *msg)
{
	int i = 0;
	int delay  = 100000;
	uint32_t status = 0;

#ifdef CONFIG_I2C_GX31X0_DEBUG
	printf("\n------------- ALL READ DATA START -------------\n");
#endif

	/*
	 * NOTE: here's one BUG for GX3001/GX3110. ACK/NOACK must be sent before reading data,
	 *
	 * or the 1st data is incorrect (device address). This is opposite to the datasheet.
	 */
	for (i = 0; i < msg->len; ++i) {

		/* send ACK/NOACK back to device */
		if (i == msg->len - 1){

			/* LAST byte: HIGH ack indicating the last one */
			__raw_writel(I2CON_I2EN | I2CON_R_ACK, i2c->regs + I2CON);
		}
		else{

			__raw_writel(I2CON_I2EN, i2c->regs + I2CON);
		}

		/* wait for the finish of operation */
		while (delay-- > 0){

			status = __raw_readl(i2c->regs + I2CON);

			if (status & (1 << 3)){

				break;
			}
		}

		if (delay <= 0){

			printf("%s(): i2c read msg->buf[%d]failed\n", __func__, i);
			return EAGAIN;
		}

		/* read data out */
		msg->buf[i] = __raw_readl(i2c->regs + I2DATA) & 0xff;

#ifdef CONFIG_I2C_GX31X0_DEBUG
		if (i && !(i % 32)) {

			printf("\n");
		}

		printf("%02x ", msg->buf[i]);

		printf("\n------------- ALL READ DATA END   -------------\n");
#endif

	}

	return 0;
}

static uint32_t gx31x0_i2c_write(struct gx31x0_i2c *i2c, struct i2c_msg *msg)
{
	int i = 0;
	int trytimes = 10;

#ifdef CONFIG_I2C_GX31X0_DEBUG
	printf("\n------------- ALL WRITTEN DATA START -------------\n");
#endif

	for (i = 0; i < msg->len; ++i) {

		trytimes = 10;

#ifdef CONFIG_I2C_GX31X0_DEBUG
		if (i && !(i % 32)) {

			printf("\n");
		}

		printf("%02x ", msg->buf[i]);
#endif
		while(trytimes-- > 0){

			__raw_writel(msg->buf[i], i2c->regs + I2DATA);
			__raw_writel(I2CON_I2EN, i2c->regs + I2CON);

			if (!gxi2c_waitforack(i2c))
				break;
		}

		if (trytimes <= 0){

			printf("%s(): i2c write msg->buf[%d]failed\n", __FUNCTION__, i);
			return EAGAIN;
		}
	}

#ifdef CONFIG_I2C_GX31X0_DEBUG
	printf("\n------------- ALL WRITTEN DATA END   -------------\n");
#endif
	return 0;
}

static int gx31x0_i2c_init(struct gx31x0_i2c *i2c)
{
	uint32_t div = 0;

	/* i2c div set */
	// div = i2c->i2c_pclk/i2c->i2c_bus_freq/4 - 1;

	/*
	 *bug for hardware, if 4 division, it fail often
	 */
	div = i2c->i2c_pclk/i2c->i2c_bus_freq/4 - 1;

	div = (div << 16) + div;
	__raw_writel(div, i2c->regs + I2DIV);

	/* enable the i2c controller, disabling interrupt now */
	__raw_writel(I2CON_I2EN, i2c->regs + I2CON);

	return 0;
}

static int gx31x0_i2c_doxfer(struct gx31x0_i2c *i2c, struct i2c_msg *msgs, int num)
{
	uint32_t i   = 0;
	uint32_t res = 0;

	I2C_DBG("\n================== I2C TRANSFERS ==================\n");

	for (i = 0; i < num; ++i)
	{
		if ((msgs[i].flags & I2C_M_NOSTART) != I2C_M_NOSTART) {

			/* send device self address simultaneously */
			I2C_DBG(" [%d] [R/W] start\n", i);

			res = gx31x0_i2c_start(i2c, msgs + i,
					((msgs[i].flags & I2C_M_RD) == I2C_M_RD) ? I2C_READ:I2C_WRITE);
			if (res)
				goto out;
		}

		if ((msgs[i].flags & I2C_M_RD) == I2C_M_RD){

			/* read operations */
			I2C_DBG(" [%d] [R] read\n", i);
			res = gx31x0_i2c_read(i2c, msgs + i);
			if (res)
				goto out;
		}
		else{
			/* write operations */
			I2C_DBG(" [%d] [W] write\n", i);
			res = gx31x0_i2c_write(i2c, msgs + i);
			if (res)
				goto out;
		}

		if ((msgs[i].flags & I2C_M_REV_DIR_ADDR) != I2C_M_REV_DIR_ADDR){

			I2C_DBG(" [%d] [S] stop\n", i);
			res = gx31x0_i2c_stop(i2c);
			if (res)
				goto out;
		}
	}

	return 0;
out:
	gx31x0_i2c_stop(i2c);

	return res;
}

/* gx31x0_i2c_xfer
 *
 * first port of call from the i2c bus code when an message needs
 * transferring across the i2c bus.
 */

static int gx31x0_i2c_xfer(struct gx_i2c_device *adap,
		struct i2c_msg *msgs, int num)
{
	int ret   = 0;
	int retry = 0;
	struct gx31x0_i2c *i2c = (struct gx31x0_i2c *)adap->dev;

	for (retry = 0; retry < adap->retries; retry++)
	{
		ret = gx31x0_i2c_doxfer(i2c, msgs, num);

		if (ret != -EAGAIN)
			return ret;

		printf("%s(): Retrying transmission (%d)\n", __func__, retry);

		//udelay(100);
	}

	return -1;
}

//---------- Access functions ------------------
static struct gx_i2c_device* gx_i2c_dev_register(int id)
{
	struct gx_i2c_device* i2c = NULL;
	struct gx_i2c_device* last_node = g_i2c_list;

	for (i2c = &g_gx_i2c_device[0]; i2c != &g_gx_i2c_device[MAX_I2C_DEVICES - 1]; i2c++)
	{
		if (i2c->used == 0)
			break;
	}

	if (i2c == &g_gx_i2c_device[MAX_I2C_DEVICES - 1]){

		printf("%s(): no free g_gx_i2c_device found\n", __func__);
		return NULL;
	}

	/* init the device node */
	i2c->i2c_devid          = id;
	i2c->used               = 1;
	i2c->next               = NULL;
	i2c->dev                = &g_gx31x0_i2c[id];

	/* add this device node at list tail */
	if (!g_i2c_list) {

		g_i2c_list = i2c;
	}
	else{
		while (last_node->next){

			last_node = last_node->next;
		}

		last_node->next = i2c;
	}

	return i2c;
}

static int gx_i2c_dev_unregister(struct gx_i2c_device* device)
{
	struct gx_i2c_device *previous_i2c  = g_i2c_list;
	struct gx_i2c_device *current_i2c   = g_i2c_list;

	if (!device)
		return -1;

	while (current_i2c)
	{
		/* delete the device node if found */
		if (device->i2c_devid == current_i2c->i2c_devid){

			if (previous_i2c==current_i2c){

				/* first node */
				g_i2c_list = current_i2c->next;
			}else{

				previous_i2c->next = current_i2c->next;
			}

			device->i2c_devid = 0;
			device->used      = 0;
			device->chip_address  = 0;
			device->address_width = 0;
			device->retries = 0;
			device->dev     = NULL;

			return 0;
		}

		previous_i2c    = current_i2c;
		current_i2c     = current_i2c->next;
	}

	/* no the specified device found */
	return -2;
}

static struct gx_i2c_device *gx_i2c_open_dev(uint32_t id)
{
	struct gx_i2c_device *i2c = g_i2c_list;

	/* find the i2c device node */
	while (i2c){

		if (i2c->i2c_devid == id){

			printf("%s(),find active i2c device,i2c_devid = %d\n", __func__, i2c->i2c_devid);

			return i2c;
		}

		i2c = i2c->next;
	}

	/* if list is NULL or device not found, create one node */
	return gx_i2c_dev_register(id);
}

static int gx_i2c_setdev(void *dev, uint32_t busid, uint32_t chip_addr,
		uint32_t address_width, int send_noack, int send_stop)
{
	struct gx_i2c_device *i2c = (struct gx_i2c_device *)dev;
	uint32_t max_busid = sizeof(g_gx31x0_i2c)/sizeof(struct gx31x0_i2c);

	if (!i2c)
		return -1;

	if (busid > max_busid)
		return -2;

	/* I2C device address should be even */
	if (chip_addr & 1)
		return -3;

	if (!address_width)
		return -4;

	i2c->chip_address         = chip_addr;
	i2c->address_width        = address_width;
	i2c->send_noack           = send_noack;
	i2c->send_stop            = send_stop;
	i2c->retries              = 2;

	gx31x0_i2c_init(i2c->dev);

	return 0;
}

static int gx_i2c_transaction_tx(void *dev, uint32_t reg_address, const uint8_t *tx_data, uint32_t count)
{
	int ret = 0;
	int num = 2;
	uint8_t buf[4] = {0};

	struct i2c_msg msgs[2];
	struct gx_i2c_device *i2c = (struct gx_i2c_device *)dev;


	if (!i2c || !tx_data || !count)
		return -1;

	/* change endianness for ARM */
	if (g_bLittleEndian){

		switch (i2c->address_width)
		{
			case 1:
				buf[0] = (uint8_t)(reg_address);
				break;

			case 2:
				buf[0] = (uint8_t)(reg_address >> 8);
				buf[1] = (uint8_t)(reg_address);
				break;

			case 3:
				buf[0] = (uint8_t)(reg_address >> 16);
				buf[1] = (uint8_t)(reg_address >> 8);
				buf[2] = (uint8_t)(reg_address);
				break;

			case 4:
				buf[0] = (uint8_t)(reg_address >> 24);
				buf[1] = (uint8_t)(reg_address >> 16);
				buf[2] = (uint8_t)(reg_address >> 8);
				buf[3] = (uint8_t)(reg_address);
				break;

				/* invalid address width */
			default:
				return -2;
		}
	}
	else /* CK */{

		switch (i2c->address_width)
		{
			case 1:
				buf[0] = (uint8_t)(reg_address);
				break;

			case 2:
				buf[0] = (uint8_t)(reg_address);
				buf[1] = (uint8_t)(reg_address >> 8);
				break;

			case 3:
				buf[0] = (uint8_t)(reg_address);
				buf[1] = (uint8_t)(reg_address >> 8);
				buf[2] = (uint8_t)(reg_address >> 16);
				break;

			case 4:
				buf[0] = (uint8_t)(reg_address);
				buf[1] = (uint8_t)(reg_address >> 8);
				buf[2] = (uint8_t)(reg_address >> 16);
				buf[3] = (uint8_t)(reg_address >> 24);
				break;

				/* invalid address width */
			default:
				return -2;
		}
	}

	/* Send chip address. */
	msgs[0].len   = i2c->address_width;
	msgs[0].addr  = i2c->chip_address;
	msgs[0].buf   = &buf[0];
 	if (i2c->send_stop)
        msgs[0].flags = 0;
    else
        msgs[0].flags = I2C_M_REV_DIR_ADDR;

	/* Write data. */
	msgs[1].len   = count;
	msgs[1].addr  = i2c->chip_address;
	msgs[1].buf   = (uint8_t *)tx_data;
	if (i2c->send_stop)
        msgs[1].flags = 0;
    else
        msgs[1].flags = I2C_M_NOSTART;

	ret = gx31x0_i2c_xfer(i2c, &msgs[0], num);

	if (ret < 0){

		printf("TX: Error during I2C_RDWR ioctl with error code: %d\n", ret);
		ret = -3;
	}

	return (ret == 0) ? count:ret;
}

static int gx_i2c_transaction_rx(void *dev, uint32_t reg_address, uint8_t *rx_data, uint32_t count)
{
	int ret = 0;
	uint8_t buf[4] = {0};
	struct i2c_msg msgs[2];
	struct gx_i2c_device *i2c = (struct gx_i2c_device *)dev;

	if (!i2c || !rx_data || !count)
		return -1;

	/* change endianness for ARM */
	if (g_bLittleEndian){

		switch (i2c->address_width)
		{
			case 1:
				buf[0] = (uint8_t)(reg_address);
				break;

			case 2:
				buf[0] = (uint8_t)(reg_address >> 8);
				buf[1] = (uint8_t)(reg_address);
				break;

			case 3:
				buf[0] = (uint8_t)(reg_address >> 16);
				buf[1] = (uint8_t)(reg_address >> 8);
				buf[2] = (uint8_t)(reg_address);
				break;

			case 4:
				buf[0] = (uint8_t)(reg_address >> 24);
				buf[1] = (uint8_t)(reg_address >> 16);
				buf[2] = (uint8_t)(reg_address >> 8);
				buf[3] = (uint8_t)(reg_address);
				break;

				/* invalid address width */
			default:
				return -2;
		}
	}
	else /* CK */
	{
		switch (i2c->address_width)
		{
			case 1:
				buf[0] = (uint8_t)(reg_address);
				break;

			case 2:
				buf[0] = (uint8_t)(reg_address);
				buf[1] = (uint8_t)(reg_address >> 8);
				break;

			case 3:
				buf[0] = (uint8_t)(reg_address);
				buf[1] = (uint8_t)(reg_address >> 8);
				buf[2] = (uint8_t)(reg_address >> 16);
				break;

			case 4:
				buf[0] = (uint8_t)(reg_address);
				buf[1] = (uint8_t)(reg_address >> 8);
				buf[2] = (uint8_t)(reg_address >> 16);
				buf[3] = (uint8_t)(reg_address >> 24);
				break;

				/* invalid address width */
			default:
				return -2;
		}
	}

	/* Send chip address. */
	msgs[0].len  = i2c->address_width;
	msgs[0].addr = i2c->chip_address;
	msgs[0].buf  = &buf[0];

	if (i2c->send_stop){

		msgs[0].flags = 0;
	}
	else{

		msgs[0].flags = I2C_M_REV_DIR_ADDR;
	}
	/* Read data. */
	msgs[1].len  = count;
	msgs[1].addr = i2c->chip_address;
	msgs[1].buf  = (uint8_t *)rx_data;

	if (i2c->send_noack){

		msgs[1].flags = I2C_M_RD ;//| I2C_M_NO_RD_ACK;
	}
	else{

		msgs[1].flags = I2C_M_RD;
	}

	ret = gx31x0_i2c_xfer(i2c, &msgs[0], 2);
	if (ret < 0){

		printf("RX: Error during I2C_RDWR ioctl with error code: %d\n", ret);
		ret = -4;
	}

	return (ret == 0) ? count:ret;
}

static int gx_i2c_do_transfer(void *dev, struct i2c_msg *msgs, int num)
{
	int ret;
	struct gx_i2c_device *i2c = (struct gx_i2c_device *)dev;

	if (!i2c || !msgs)
		return -1;

	ret = gx31x0_i2c_xfer(i2c, &msgs[0], num);

	if (ret < 0){

		printf("XFR: Error during I2C_RDWR ioctl with error code: %d\n", ret);
		ret = -2;
	}

	return ret;
}

static int gx_i2c_closedev(void *dev)
{
	return gx_i2c_dev_unregister((struct gx_i2c_device *)dev);
}

//-----------Export functions-----------------
void *gx_i2c_open(uint32_t id)
{
	return (void *)gx_i2c_open_dev(id);
}
/* busid:         0: I2C1, 1: I2C2, 2: I2C3, 3: I2C4 ... */
/* chip_addr:     device address, should be even */
/* address_width: device register address, 1 or 2 bytes, always */
/* send_noack:    (rx) NOACK signal maybe necessary for all chips */
/* send_stop:     (rx) means STOP is necessary or not before restart, it's optional, always */
int gx_i2c_set(void *dev, uint32_t busid, uint32_t chip_addr, uint32_t address_width,
		int send_noack, int send_stop)
{
	return gx_i2c_setdev(dev, busid, chip_addr, address_width, send_noack, send_stop);
}

int gx_i2c_tx(void *dev, uint32_t reg_address, const uint8_t *tx_data, uint32_t count)
{
	return gx_i2c_transaction_tx(dev, reg_address, tx_data, count);
}

int gx_i2c_rx(void *dev, uint32_t reg_address, uint8_t *rx_data, uint32_t count)
{
	return gx_i2c_transaction_rx(dev, reg_address, rx_data, count);
}

int gx_i2c_transfer(void *dev, struct i2c_msg *msgs, int num)
{
	return gx_i2c_do_transfer(dev, msgs, num);
}

int gx_i2c_close(void *dev)
{
	return gx_i2c_closedev(dev);
}
