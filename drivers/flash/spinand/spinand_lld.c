/*
spinand_lld.c

Copyright (c) 2009-2010 Micron Technology, Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

*/
#include "spinand.h"

#define mu_spi_nand_driver_version "Beagle-MTD_01.00_Linux2.6.33_20100507"

/****************************************************************************/

/**
   OOB area specification layout:  Total 32 available free bytes.
*/
static struct nand_ecclayout spinand_oob_64 = {
	.eccbytes = 24,
	.eccpos = {
		   1, 2, 3, 4, 5, 6,
		   17, 18, 19, 20, 21, 22,
		   33, 34, 35, 36, 37, 38,
		   49, 50, 51, 52, 53, 54, },
	.oobavail = 32,
	.oobfree = {
		{.offset = 8,
		 .length = 8},
		{.offset = 24,
		 .length = 8},
		{.offset = 40,
		 .length = 8},
		{.offset = 56,
		 .length = 8}, }
};
static struct nand_ecclayout spinand_oob_gd64 = {
	.eccbytes = 16,
	.eccpos = {
		   12, 13, 14, 15,
		   28, 29, 30, 31,
		   44, 45, 46, 47,
		   60, 61, 62, 63, },
	.oobavail = 32,
	.oobfree = {
		{.offset = 4,
		 .length = 8},
		{.offset = 20,
		 .length = 8},
		{.offset = 36,
		 .length = 8},
		{.offset = 52,
		 .length = 8}, }
};

struct spinand_info g_spinand_info;

/**
 * spinand_cmd - to process a command to send to the SPI Nand
 * 
 * Description:
 *    Set up the command buffer to send to the SPI controller.
 *    The command buffer has to initized to 0
 */
int spinand_cmd(struct spinand_cmd *cmd)
{
	int ret = 0;
	u8 dummy = 0xff;

	__raw_writel(SFLASH_CONTROL_VALUE, REG_BASE_SPIFLASH + SFLA_SPI_CR);

	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);

	spi_sendcmd((char *)&cmd->cmd, 1);
	spi_sendcmd((char *)cmd->addr, cmd->n_addr);
	spi_sendcmd((char *)&dummy, cmd->n_dummy);

	if (cmd->n_tx)
	{
		spi_senddata((char *)cmd->tx_buf, cmd->n_tx);
	}

	if (cmd->n_rx)
	{
		spi_recvdata((char *)cmd->rx_buf, cmd->n_rx);
	}

	spi_csoutput_disable();

	return ret; 
}

/**
 * spinand_reset- send reset command "0xff" to the Nand device
 * 
 * Description:
 *    Reset the SPI Nand with the reset command 0xff
 */
static int spinand_reset(void)
{
	struct spinand_cmd cmd = {0};

	cmd.cmd = CMD_RESET;

	return spinand_cmd(&cmd);
}
/**
 * spinand_read_id- Read SPI Nand ID
 * 
 * Description:
 *    Read ID: read two ID bytes from the SPI Nand device
 */
static int spinand_read_id(u8 *id)
{
	struct spinand_cmd cmd = {0};
	ssize_t retval;

	
	cmd.cmd = CMD_READ_ID;
	cmd.n_dummy = 1;
	cmd.n_rx = 2;
	cmd.rx_buf = id;
	
	retval = spinand_cmd(&cmd);

	if (retval != 0) {
		printf("error %d reading id\n",
				(int) retval);
		return retval;
	}
	
	return 0;	
}

/**
 * spinand_lock_block- send write register 0x1f command to the Nand device
 * 
 * Description:
 *    After power up, all the Nand blocks are locked.  This function allows
 *    one to unlock the blocks, and so it can be wriiten or erased.
 */
static int spinand_lock_block(u8 lock)
{
	struct spinand_cmd cmd = {0};
	ssize_t retval;
	
	cmd.cmd = CMD_WRITE_REG;
	cmd.n_addr = 1;
	cmd.addr[0] = REG_BLOCK_LOCK;
	cmd.n_tx = 1;
	cmd.tx_buf = &lock;
	
	retval = spinand_cmd(&cmd);

	if (retval != 0) {
		printf("error %d lock block\n",
				(int) retval);
		return retval;
	}
	
	return 0;	
}

/**
 * spinand_read_status- send command 0xf to the SPI Nand status register
 * 
 * Description:
 *    After read, write, or erase, the Nand device is expected to set the busy status.
 *    This function is to allow reading the status of the command: read, write, and erase.
 *    Once the status turns to be ready, the other status bits also are valid status bits.
 */
static int spinand_read_status(u8 *status)
{
	struct spinand_cmd cmd = {0};
	ssize_t retval;
	
	cmd.cmd = CMD_READ_REG;
	cmd.n_addr = 1;
	cmd.addr[0] = REG_STATUS;
	cmd.n_rx = 1;
	cmd.rx_buf = status;
	
	retval = spinand_cmd(&cmd);

	if (retval != 0) {
		printf("error %d reading status register\n",
				(int) retval);
		return retval;
	}

	//printk("func(%s) line(%d):status=0x%x\n", __func__, __LINE__, *status);

	return 0;
}

/**
 * spinand_get_otp- send command 0xf to read the SPI Nand OTP register
 * 
 * Description:
 *   There is one bit( bit 0x10 ) to set or to clear the internal ECC.
 *   Enable chip internal ECC, set the bit to 1
 *   Disable chip internal ECC, clear the bit to 0
 */
static int spinand_get_otp(u8* otp)
{
	struct spinand_cmd cmd = {0};
	ssize_t retval;
	
	cmd.cmd = CMD_READ_REG;
	cmd.n_addr = 1;
	cmd.addr[0] = REG_OTP;
	cmd.n_rx = 1;
	cmd.rx_buf = otp;
	
	retval = spinand_cmd(&cmd);

	if (retval != 0) {
		printf("error %d get otp\n",
				(int) retval);
		return retval;
	}
	
	return 0;	
}


/**
 * spinand_set_otp- send command 0x1f to write the SPI Nand OTP register
 * 
 * Description:
 *   There is one bit( bit 0x10 ) to set or to clear the internal ECC.
 *   Enable chip internal ECC, set the bit to 1
 *   Disable chip internal ECC, clear the bit to 0
 */
static int spinand_set_otp(u8* otp)
{
	struct spinand_cmd cmd = {0};
	ssize_t retval;
	
	cmd.cmd = CMD_WRITE_REG;
	cmd.n_addr = 1;
	cmd.addr[0] = REG_OTP;
	cmd.n_tx = 1;
	cmd.tx_buf = otp;
	
	retval = spinand_cmd(&cmd);

	if (retval != 0) {
		printf("error %d set otp\n",
				(int) retval);
		return retval;
	}
	
	return 0;
}

/**
 * sspinand_enable_ecc- send command 0x1f to write the SPI Nand OTP register
 * 
 * Description:
 *   There is one bit( bit 0x10 ) to set or to clear the internal ECC.
 *   Enable chip internal ECC, set the bit to 1
 *   Disable chip internal ECC, clear the bit to 0
 */
static int spinand_enable_ecc(struct spinand_info *info)
{
	ssize_t retval;
	u8 otp = 0;
	
	retval = spinand_get_otp(&otp);

	if ((otp & OTP_ECC_MASK) == OTP_ECC_MASK)
	{
		return 0;
	}
	else
	{
		otp |= OTP_ECC_MASK;
		retval = spinand_set_otp(&otp);
		retval = spinand_get_otp(&otp);
		return retval;
	}
}

static int spinand_disable_ecc(void)
{
	ssize_t retval;
	u8 otp = 0;
	
	retval = spinand_get_otp(&otp);

	if ((otp & OTP_ECC_MASK) == OTP_ECC_MASK)
	{
		otp &= ~OTP_ECC_MASK;
		retval = spinand_set_otp(&otp);
		retval = spinand_get_otp(&otp);
		return retval;
	}
	else
	{
		return 0;
	}
}

/**
 * sspinand_write_enable- send command 0x06 to enable write or erase the Nand cells
 * 
 * Description:
 *   Before write and erase the Nand cells, the write enable has to be set.
 *   After the write or erase, the write enable bit is automatically cleared( status register bit 2 )
 *   Set the bit 2 of the status register has the same effect
 */
static int spinand_write_enable(void)
{
	struct spinand_cmd cmd = {0};

	cmd.cmd = CMD_WR_ENABLE;

	return spinand_cmd(&cmd);
}

static int spinand_read_page_to_cache(u16 page_id)
{
	struct spinand_cmd cmd = {0};
	u16 row;

	row = page_id;

	cmd.cmd = CMD_READ;
	cmd.n_addr = 3;
	cmd.addr[1] = (u8)((row&0xff00)>>8);
	cmd.addr[2] = (u8)(row&0x00ff);

	return spinand_cmd(&cmd);
}

/**
 * spinand_read_from_cache- send command 0x03 to read out the data from the cache register( 2112 bytes max )
 * 
 * Description:
 *   The read can specify 1 to 2112 bytes of data read at the coresponded locations.
 *   No tRd delay.
 */
static int spinand_read_from_cache(u16 byte_id, u16 len, u8* rbuf)
{
	struct spinand_cmd cmd = {0};
	u16 column;

	column = byte_id;

	cmd.cmd = CMD_READ_RDM;
	cmd.n_addr = 2;
	cmd.addr[0] = (u8)((column&0xff00)>>8);
	cmd.addr[1] = (u8)(column&0x00ff);
	cmd.n_dummy = 1;
	cmd.n_rx = len;
	cmd.rx_buf = rbuf;
	
	return spinand_cmd(&cmd);	
}

/**
 * spinand_read_page-to read a page with:
 * @page_id: the physical page number
 * @offset:  the location from 0 to 2111
 * @len:     number of bytes to read
 * @rbuf:    read buffer to hold @len bytes
 *
 * Description:
 *   The read icludes two commands to the Nand: 0x13 and 0x03 commands
 *   Poll to read status to wait for tRD time.
 */
static int spinand_read_page(u16 page_id, u16 offset, u16 len, u8* rbuf)
{
	ssize_t retval;
	u8 status = 0;
	
	/*printk("func(%s) line(%d):page_id=%d, offset=%d, len=%d.\n", __func__, __LINE__, \
			page_id, offset, len);*/

	retval = spinand_read_page_to_cache(page_id);

	while (1)
	{
		retval = spinand_read_status(&status);
		if (retval<0) {
			printf("error %d reading status register\n",
					(int) retval);
			return retval;
		}

		if ((status & STATUS_OIP_MASK) == STATUS_READY)
		{
			if ((status & STATUS_ECC_MASK) == STATUS_ECC_ERROR)
			{
				printf("ecc error, page=%d\n", page_id);
				return -1;
			}
			break;
		}
	}

	retval = spinand_read_from_cache(offset, len, rbuf);
	return 0;
		
}

/**
 * spinand_program_data_to_cache--to write a page to cache with:
 * @byte_id: the location to write to the cache
 * @len:     number of bytes to write
 * @rbuf:    read buffer to hold @len bytes
 *
 * Description:
 *   The write command used here is 0x84--indicating that the cache is not cleared first.
 *   Since it is writing the data to cache, there is no tPROG time.
 */
static int spinand_program_data_to_cache(u16 byte_id, u16 len, u8* wbuf)
{
	struct spinand_cmd cmd = {0};
	u16 column;

	column = byte_id;

	cmd.cmd = CMD_PROG_PAGE_CLRCACHE;
	cmd.n_addr = 2;
	cmd.addr[0] = (u8)((column&0xff00)>>8);
	cmd.addr[1] = (u8)(column&0x00ff);
	cmd.n_tx = len;
	cmd.tx_buf = wbuf;

	return spinand_cmd(&cmd);
}

/**
 * spinand_program_execute--to write a page from cache to the Nand array with:
 * @page_id: the physical page location to write the page.
 *
 * Description:
 *   The write command used here is 0x10--indicating the cache is writing to the Nand array.
 *   Need to wait for tPROG time to finish the transaction.
 */
static int spinand_program_execute(u16 page_id)
{
	struct spinand_cmd cmd = {0};
	u16 row;

	row = page_id;

	cmd.cmd = CMD_PROG_PAGE_EXC;
	cmd.n_addr = 3;
	cmd.addr[1] = (u8)((row&0xff00)>>8);
	cmd.addr[2] = (u8)(row&0x00ff);

	return spinand_cmd(&cmd);
}

/**
 * spinand_program_page--to write a page with:
 * @page_id: the physical page location to write the page.
 * @offset:  the location from the cache starting from 0 to 2111
 * @len:     the number of bytes to write 
 * @wbuf:    the buffer to hold the number of bytes
 *
 * Description:
 *   The commands used here are 0x06, 0x84, and 0x10--indicating that the write enable is first
 *   sent, the write cache command, and the write execute command
 *   Poll to wait for the tPROG time to finish the transaction.
 */
static int spinand_program_page(u16 page_id, u16 offset, u16 len, u8* wbuf)
{
	ssize_t retval;
	u8 status = 0;

	retval = spinand_write_enable();
	
	retval = spinand_program_data_to_cache(offset, len, wbuf);

	retval = spinand_program_execute(page_id);

	while (1)
	{
		retval = spinand_read_status(&status);
		if (retval<0) {
			printf("error %d reading status register\n",
					(int) retval);
			return retval;
		}

		if ((status & STATUS_OIP_MASK) == STATUS_READY)
		{

			if ((status & STATUS_P_FAIL_MASK) == STATUS_P_FAIL)
			{
				printf("program error, page=%d\n", page_id);
				return -1;
			}
			else
				break;
		}
	}

	return 0;
}

/**
 * spinand_erase_block_erase--to erase a page with:
 * @block_id: the physical block location to erase.
 *
 * Description:
 *   The command used here is 0xd8--indicating an erase command to erase one block--64 pages
 *   Need to wait for tERS.
 */
static int spinand_erase_block_erase(u16 block_id)
{
	struct spinand_cmd cmd = {0};
	u16 row;

	row = block_id << 6;
	cmd.cmd = CMD_ERASE_BLK;
	cmd.n_addr = 3;
	cmd.addr[1] = (u8)((row&0xff00)>>8);
	cmd.addr[2] = (u8)(row&0x00ff);

	return spinand_cmd(&cmd);	
}

/**
 * spinand_erase_block--to erase a page with:
 * @block_id: the physical block location to erase.
 *
 * Description:
 *   The commands used here are 0x06 and 0xd8--indicating an erase command to erase one block--64 pages
 *   It will first to enable the write enable bit ( 0x06 command ), and then send the 0xd8 erase command
 *   Poll to wait for the tERS time to complete the tranaction.
 */
static int spinand_erase_block(u16 block_id)
{
	ssize_t retval;
	u8 status= 0;

	retval = spinand_write_enable();
	
	retval = spinand_erase_block_erase(block_id);

	while (1)
	{
		retval = spinand_read_status(&status);
		if (retval<0) {
			printf("error %d reading status register\n",
					(int) retval);
			return retval;
		}

		if ((status & STATUS_OIP_MASK) == STATUS_READY)
		{
			if ((status & STATUS_E_FAIL_MASK) == STATUS_E_FAIL)
			{
				printf("erase error, block=%d\n", block_id);
				return -1;
			}
			else
				break;
		}
	}

	return 0;
}

/*
* spinand_get_info: get NAND info, from read id or const value 

 * Description:
 *   To set up the device parameters.
 */
static int spinand_get_info(struct spinand_info *info, u8* id)
{
	int ret = -1;

	if (id[0]==0x2C && (id[1]==0x11 || id[1]==0x12 || id[1]==0x13))
	{
		info->mid = id[0];
		info->did = id[1];
		info->name = "MT29F1G01ZAC";
		info->nand_size = (1024 * 64 * 2112);
		info->usable_size = (1024 * 64 * 2048);
		info->block_size = (2112*64);
		info->block_main_size = (2048*64);
		info->block_num_per_chip = 1024;
		info->page_size = 2112;
		info->page_main_size = 2048;
		info->page_spare_size = 64;
		info->page_num_per_block = 64;

		info->block_shift = 17;
		info->block_mask = 0x1ffff;

		info->page_shift = 11;
		info->page_mask = 0x7ff;
		
		info->ecclayout = &spinand_oob_64;

		ret = 0;
	}	
	
	if ((id[0] == 0xf1 && id[1] == 0xc8) || ((id[0] == 0xc8) && id[1] == 0xf1))
	{
		info->mid = id[0];
		info->did = id[1];
		info->name = "GD5F1G";
		info->nand_size = (1024 * 64 * 2112);
		info->usable_size = (1024 * 64 * 2048);
		info->block_size = (2112*64);
		info->block_main_size = (2048*64);
		info->block_num_per_chip = 1024;
		info->page_size = 2112;
		info->page_main_size = 2048;
		info->page_spare_size = 64;
		info->page_num_per_block = 64;

		info->block_shift = 17;
		info->block_mask = 0x1ffff;

		info->page_shift = 11;
		info->page_mask = 0x7ff;
	
		info->ecclayout = &spinand_oob_gd64;

		ret = 0;
	}

	return ret;
}

/**
 * spinand_probe - [spinand Interface] 
* @spi_nand: registered device driver.
 *
 * Description:
 *   To set up the device driver parameters to make the device available.
 */
int spinand_init(int verbose)
{
	ssize_t retval;
	u8 id[2]= {0};
	struct spinand_info *info = &g_spinand_info;

	retval = spinand_reset();
	retval = spinand_reset();
	retval = spinand_read_id((u8*)&id);
	if (id[0]==0 && id[1]==0)
	{
		printf("SPINAND: read id error! 0x%02x, 0x%02x!\n", id[0], id[1]); 
		return -1;
	}

	if((retval = spinand_get_info(info, (u8*)&id)) != 0){
		printf("SPINAND: spinand get info error.\n");
		return -1;
	}

	printf("SPINAND: 0x%02x, 0x%02x, %s\n", id[0], id[1], info->name); 

	info->buf = malloc(info->page_size);
	if (!info->buf){
		printf("spi nand chip->buf malloc failed.\n");
		return -1;
	}

	info->oobbuf = malloc(info->ecclayout->oobavail);
	if (!info->oobbuf){
		printf("spi nand chip->oobbuf malloc failed.\n");
		return -1;
	}

	info->reset = spinand_reset;
	info->read_id = spinand_read_id;
	info->read_page = spinand_read_page;
	info->program_page = spinand_program_page;
	info->erase_block = spinand_erase_block;

	retval = spinand_lock_block(BL_ALL_UNLOCKED);
	retval = spinand_enable_ecc(info);

	return 0;
}

