/*
 * (C) Copyright 2006 OpenMoko, Inc.
 * Author: Harald Welte <laforge@openmoko.org>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */
#include "stdio.h"
#include "string.h"

#include "io.h"
#include "util.h"
#include "types.h"
#include "config.h"
#include "gxhwlib_registers.h"

#include "gx_api.h"


#include "gx3xxx_nand.h"

#if 0
#define DEBUGN	printf
#else
#define DEBUGN(x, args ...) {}
#endif

/* about cfg_module */
#define NFC_EN                      (0x1 << 16)
#define RST_DATAFIFO                (0x1 << 18)
#define CPU_LITTLE_ENDIAN           (0x1 << 20)

/* about ctl_receive */
#define RECEIVE_DATA_EN             (0x1 << 0)
#define RECEIVE_STATUS_EN           (0x1 << 1)
#define WANT_READ_DATA_COUNT_2048   (2048 << 16)
#define WANT_READ_DATA_COUNT_512    (512 << 16)
#define WANT_READ_DATA_COUNT_64     (64 << 16)
#define WANT_READ_DATA_COUNT_16     (16 << 16)
#define WANT_READ_DATA_COUNT_4      (4 << 16)
#define WANT_READ_DATA_COUNT_2      (2 << 16)
#define WANT_READ_DATA_COUNT_1      (1 << 16)

/* about cfg_datafifo */
#define RX_DATAFIFO_LEVEL           (0x3F << 16)
#define TX_DATAFIFO_LEVEL           (0x3F << 0)

/* about status_reg1 */
#define STATUS_DEVICE_READY         0xff00
#define STATUS_REG_NAND4_READY      (0x1 << 11)
#define STATUS_REG_NAND3_READY      (0x1 << 10)
#define STATUS_REG_NAND2_READY      (0x1 << 9)
#define STATUS_REG_NAND1_READY      (0x1 << 8)
#define STATUS_REG_OP_DONE          (0x1 << 7)
#define STATUS_ECC_OP_DONE          (0x1 << 6)
#define STATUS_RX_DATA_DONE         (0x1 << 1)
#define STATUS_TX_DATA_DONE         (0x1 << 0)

/* about status_reg2 */
#define STATUS_DATA_WRONG           (0x1 << 8)
#define STATUS_ERR_CAN_CORRECT      (0x1 << 9)

/* about ecc */
#define ECC_SIZE_512                (512 << 16)
#define ECC_TYPE_12                 (0xc << 4)
#define ECC_TYPE_10                 (0xa << 4)
#define ECC_TYPE_8                  (0x8 << 4)
#define ECC_TYPE_6                  (0x6 << 4)
#define ECC_TYPE_4                  (0x4 << 4)
#define ECC_TYPE_2                  (0x2 << 4)
#define ECC_DECODE                  (0x1 << 3)
#define ECC_EN                      (0x1 << 2)
#define ECC_RESET                   (0x1 << 0)

static __inline__ uint32_t nandflash_readl(volatile unsigned long addr)
{
	return __raw_readl(addr);
}
static uint8_t scan_ff_pattern[] = {0xff};

static struct nand_bbt_descr gx3xxx_badblock_pattern = {
	.options = 0,
	.offs = 0,
	.len = 1,
	.pattern = scan_ff_pattern
};
static void gx3xxx_nand_read_buf(struct mtd_info *mtd, uint8_t *buf, uint32_t len)
{
	uint32_t val;
	uint32_t* buf_int = (uint32_t *)buf;
	DEBUGN("len = %d.\n", len);

#if 0
	/*
	 * nfc module enable 
	 */
	val = nandflash_readl(REG_BASE_NANDFLASH + NFC_CFG_MODULE);

	__raw_writel(val|0x00040000,REG_BASE_NANDFLASH + NFC_CFG_MODULE);

	/*
	 * we should clear the fifo especialy int High Freq
	 */
	val = nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	__raw_writel(val | 0xff, REG_BASE_NANDFLASH + NFC_STATUS_REG1);
#endif
	//
	if(!len)
		return;

	__raw_writel(0x03010402, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);   

	__raw_writel(len<<16, REG_BASE_NANDFLASH + NFC_CTRL_RECEIVE);    //read  n byte
	val = nandflash_readl(REG_BASE_NANDFLASH + NFC_CTRL_RECEIVE);    
	__raw_writel(RECEIVE_DATA_EN | val, REG_BASE_NANDFLASH + NFC_CTRL_RECEIVE);    //read  4 byte

	len >>= 2;

	while (len) 
	{
		*buf_int++ = nandflash_readl(REG_BASE_NANDFLASH + NFC_RDDATA_FIFO);
		//*buf_int++ = *(volatile uint32_t *)(REG_BASE_NANDFLASH + NFC_RDDATA_FIFO);

		len--;
	}

	while(!(nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & (0x1<<4)));
	__raw_writel(STATUS_RX_DATA_DONE, REG_BASE_NANDFLASH + NFC_STATUS_REG1);

}

static void gx3xxx_nand_write_buf(struct mtd_info *mtd, const uint8_t *buf, uint32_t len)
{
	int i, j;
	uint32_t val;
	uint32_t* buf_int = (uint32_t *)buf;

	//val = nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	//__raw_writel(val|0xff, REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	//while(!(nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & (0x1<<8)));

	// val = nandflash_readl(REG_BASE_NANDFLASH + NFC_CFG_MODULE);
	// __raw_writel(val|0x00040000,REG_BASE_NANDFLASH + NFC_CFG_MODULE);

	/*
	 * we should clear the fifo especialy int High Freq
	 */
	__raw_writel(0x03030504, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);
	__raw_writel((len<<16), REG_BASE_NANDFLASH + NFC_STATUS_REG2);

	int data1 = (len<=64)? 1:len >> 8; 
	int data2 = (len<=64)?(len>>2):(256 >> 2);

	for(i = 0; i < data1; i++) 
	{
		for(j = 0; j < data2;  j++)
		{
			__raw_writel(0x03030504, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);
			__raw_writel(*buf_int++, REG_BASE_NANDFLASH + NFC_WRDATA_FIFO);
		}
		while(!(nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & (0x1<<4)));
	}
	//val = nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	//__raw_writel(val|STATUS_TX_DATA_DONE, REG_BASE_NANDFLASH + NFC_STATUS_REG1);

}

static uint8_t gx3xxx_nand_read_byte(struct mtd_info *mtd)
{
	struct nand_chip *chip = mtd->priv;

	__raw_writel(0x03030504, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);
	__raw_writel(RECEIVE_DATA_EN | WANT_READ_DATA_COUNT_1, REG_BASE_NANDFLASH + NFC_CTRL_RECEIVE);

	while (!(nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & STATUS_RX_DATA_DONE));
	__raw_writel(STATUS_RX_DATA_DONE, REG_BASE_NANDFLASH + NFC_STATUS_REG1);


	return readb(chip->IO_ADDR_R);
}

static u16 gx3xxx_nand_read_word(struct mtd_info *mtd)
{
	struct nand_chip *chip = mtd->priv;

	__raw_writel(0x1010402, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);
	__raw_writel(RECEIVE_DATA_EN | WANT_READ_DATA_COUNT_2, REG_BASE_NANDFLASH + NFC_CTRL_RECEIVE);

	while (!(nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & STATUS_RX_DATA_DONE));
	__raw_writel(STATUS_RX_DATA_DONE, REG_BASE_NANDFLASH + NFC_STATUS_REG1);

	__raw_writel(0x00010302, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);

	return readw(chip->IO_ADDR_R);
}

static int gx3xxx_nand_verify_buf(struct mtd_info *mtd, const uint8_t *buf, uint32_t len)
{
	int bsize;
	uint8_t tmp[512];
	
	struct nand_chip *chip = mtd->priv;

	while (len) {
		bsize = min(len, 512);
		chip->read_buf(mtd, tmp, bsize);

		if (memcmp(buf, tmp, bsize))
			return 1;

		buf += bsize;
		len -= bsize;
	}

	return 0;
}

static void gx3xxx_nand_select_chip(struct mtd_info *mtd, int chip)
{

	DEBUGN("gx3xxx_nand: in %s.\n", __FUNCTION__);
	if (chip < 0) {
	
		__raw_writel(0x0, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEL);
		DEBUGN("gx3xxx_nand: deselected all the chip.\n");
		
		return ;
	}

	switch (chip) {

		case 0:
			__raw_writel(0x1, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEL);
			DEBUGN("gx3xxx_nand: select the first chip.\n");
			break;

		case 1:
			__raw_writel(0x2, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEL);
			break;

		case 2:
			__raw_writel(0x4, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEL);
			break;

		case 3:
			__raw_writel(0x8, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEL);
			break;

		default:
			DEBUGN("gx3xxx_nand: error in the select chip number.\n");
			break;
	}
}

static void gx3xxx_nand_hwcontrol(struct mtd_info *mtd, int cmd, uint32_t ctrl)
{
	int flag = -1;
	uint32_t nfc_cfg_module;

	DEBUGN("hwcontrol(): 0x%02x 0x%02x\n", cmd, ctrl);

	if (cmd != NAND_CMD_NONE) 
	{
		if (ctrl & NAND_CLE) 
		{
			writeb(cmd, REG_BASE_NANDFLASH + NFC_CMD_REG);
			flag = 1;
			DEBUGN("gx3110_nand: send cmd: 0x%x.\n", cmd);
		} 

		if (ctrl & NAND_ALE) 
		{
			writeb(cmd, REG_BASE_NANDFLASH + NFC_ADDR_REG);
			flag = 1;
			DEBUGN("gx3110_nand: send addr: 0x%x.\n", cmd);
		}

		if (flag) 
		{
			DEBUGN("gx3110_nand: begin wait status: \n");
			while(!(nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & STATUS_REG_OP_DONE));
			__raw_writel(STATUS_REG_OP_DONE, REG_BASE_NANDFLASH + NFC_STATUS_REG1);
			DEBUGN("gx3110_nand: wait status over: \n");
		}
	}


	if (ctrl & NAND_NCE) 
	{
		nfc_cfg_module = nandflash_readl(REG_BASE_NANDFLASH + NFC_CFG_MODULE);
		nfc_cfg_module |= (NFC_EN);
		__raw_writel(nfc_cfg_module, REG_BASE_NANDFLASH + NFC_CFG_MODULE);
		DEBUGN("gx3110_nand: ce \n");
	} 
	else
	{
		nfc_cfg_module = nandflash_readl(REG_BASE_NANDFLASH + NFC_CFG_MODULE);
		nfc_cfg_module &= ~(NFC_EN);
		__raw_writel(nfc_cfg_module, REG_BASE_NANDFLASH + NFC_CFG_MODULE);
		DEBUGN("gx3110_nand: nce \n");
	}

	DEBUGN("gx3110_nand: out %s.\n", __FUNCTION__);
}

static int gx3xxx_nand_dev_ready(struct mtd_info *mtd)
{
	uint32_t status;

	DEBUGN("dev_ready\n");
	while(!(status = (nandflash_readl(REG_BASE_NANDFLASH + NFC_STATUS_REG1) & STATUS_DEVICE_READY)));

	status >>= 8;

	if (status & 0x1)
		__raw_writel(STATUS_REG_NAND1_READY, REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	else if (status & 0x2)
		__raw_writel(STATUS_REG_NAND2_READY, REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	else if (status & 0x4)
		__raw_writel(STATUS_REG_NAND3_READY, REG_BASE_NANDFLASH + NFC_STATUS_REG1);
	else if (status & 0x8)
		__raw_writel(STATUS_REG_NAND4_READY, REG_BASE_NANDFLASH + NFC_STATUS_REG1);

	return (int)status;
}

void gx3xxx_nand_enable_hwecc(struct mtd_info *mtd, int mode)
{
	// struct nand_chip *this = mtd->priv;

	DEBUGN("gx3xxx_nand_enable_hwecc(%p, %d)\n", mtd, mode);
	switch (mode) {
		case NAND_ECC_READ:
			__raw_writel(ECC_SIZE_512 | ECC_TYPE_4 
					| ECC_DECODE | ECC_RESET 
					| ECC_EN, (REG_BASE_NANDFLASH + NFC_CFG_ECC));
			break;

		case NAND_ECC_WRITE:
			__raw_writel(ECC_SIZE_512 | ECC_TYPE_4 
					| ECC_RESET | ECC_EN, (REG_BASE_NANDFLASH + NFC_CFG_ECC));
			break;

		default:
			printk("unknown the hwecc mode\n");
			break;
	}
}



int board_nand_init(struct nand_chip *nand)
{
	uint32_t nfc_cfg_module;
	static int chip_nr = 0;

	struct mtd_info *mtd;

	DEBUGN("board_nand_init()\n");
	mtd = &nand_info[chip_nr++];
	// mtd->priv = nand;

	/* initialize nand_chip data structure */
	nand->IO_ADDR_R = (void *)REG_BASE_NANDFLASH + NFC_RDDATA_FIFO;
	nand->IO_ADDR_W = (void *)REG_BASE_NANDFLASH + NFC_WRDATA_FIFO;

	/* read_buf and write_buf are default */
	nand->read_buf  = gx3xxx_nand_read_buf;
	nand->write_buf = gx3xxx_nand_write_buf;

	/* read_byte and write_byte are default */
	nand->read_byte = gx3xxx_nand_read_byte;
	nand->read_word = gx3xxx_nand_read_word;

	nand->verify_buf  = gx3xxx_nand_verify_buf;
	nand->select_chip = gx3xxx_nand_select_chip;

	/* hwcontrol always must be implemented */
	nand->cmd_ctrl  = gx3xxx_nand_hwcontrol;
	//nand->cmdfunc = gx3xxx_nand_command;

	nand->dev_ready  = gx3xxx_nand_dev_ready;
	nand->chip_delay = 30;

	nand->badblock_pattern = &gx3xxx_badblock_pattern;

	//nand->options = 0;
	nand->options = NAND_NO_READRDY | NAND_NO_AUTOINCR;

	/* initialize hardware, setup NFC: littrle endian trasnfer */
	nfc_cfg_module  = nandflash_readl(REG_BASE_NANDFLASH + NFC_CFG_MODULE);
	nfc_cfg_module |= (NFC_EN);
	__raw_writel(nfc_cfg_module, REG_BASE_NANDFLASH + NFC_CFG_MODULE);

	__raw_writel(0x03020403, REG_BASE_NANDFLASH + NFC_CFG_NAND_SEQUENCE);

	DEBUGN("end of nand_init\n");

	return 0;
}
