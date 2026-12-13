#ifndef __GX31X0_I2C_
#define __GX31X0_I2C_

#define I2CON_W_ACK      (1 << 1) //write ack
#define I2CON_R_ACK      (1 << 2) //read ack
#define I2CON_SI         (1 << 3) //operatin finish
#define I2CON_STO        (1 << 4) //stop
#define I2CON_STA        (1 << 5) //start
#define I2CON_I2EN       (1 << 6) //module enable
#define I2CON_I2IE       (1 << 7) //interrupt enable

#define EAGAIN           11    /* Try again later */

enum {
	I2CON = 0x0,
	I2DATA = 0x4,
	I2DIV = 0x8,
};

enum {
	I2C_READ = 0,
	I2C_WRITE
};

struct i2c_msg {
	unsigned short addr;
	unsigned short flags;

#define I2C_M_RD           0x0001
#define I2C_M_TEN          0x0010
#define I2C_M_RECV_LEN     0x0400
#define I2C_M_NO_RD_ACK    0x0800
#define I2C_M_IGNORE_NAK   0x1000
#define I2C_M_REV_DIR_ADDR 0x2000
#define I2C_M_NOSTART      0x4000

	unsigned short len;
	uint8_t        *buf;
};

struct i2c_rdwr_ioctl_data {
	struct i2c_msg msgs[2];
	int nmsgs;
};

struct gx31x0_i2c {
	uint32_t regs;
	unsigned long i2c_pclk;
	unsigned long i2c_bus_freq;
};

struct gx_i2c_device {
	
	int           i2c_devid; /* the id is i2c device id */
	int           used;
	uint32_t      chip_address;
	uint32_t      address_width; /* 1 or 2 bytes, often */
	int           send_noack;
	int           send_stop;
	int           retries;
	struct gx31x0_i2c    *dev;
	struct gx_i2c_device *next;	
};

extern void *gx_i2c_open(uint32_t id);
extern int  gx_i2c_set(void *dev, uint32_t busid, uint32_t chip_addr, uint32_t address_width, 
		int send_noack, int send_stop);
extern int  gx_i2c_tx(void *dev, uint32_t reg_address, const uint8_t *tx_data, uint32_t count);

int gx_i2c_rx(void *dev, uint32_t reg_address, uint8_t *rx_data, uint32_t count);
int gx_i2c_close(void *dev);

#endif

