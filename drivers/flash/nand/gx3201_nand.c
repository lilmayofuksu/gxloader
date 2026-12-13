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
#include "gx3201_nand.h"
#include "linux/dma-mapping.h"

#include "nand.h"

#define CONFIG_NAND_LITTLE_ENDIAN

#ifdef CONFIG_NAND_LITTLE_ENDIAN

#define TIME_PARAMS_8 0x00030504
#define TIME_PARAMS 0x03030504
/*
#define WDMA_TIME_PARAMS 0x13020403
#define RDMA_TIME_PARAMS 0x13020403
*/
#define WDMA_TIME_PARAMS 0x03030504
#define RDMA_TIME_PARAMS 0x03030504
#define __nand_bswap_constant_32(x)     \
	(u32)((((u32)(x) & 0xff000000u) >> 24) |    \
	(((u32)(x) & 0x00ff0000u) >>  8) |  \
	(((u32)(x) & 0x0000ff00u) <<  8) |  \
	(((u32)(x) & 0x000000ffu) << 24))
#else
#define TIME_PARAMS_8 0x10030504
#define TIME_PARAMS 0x13030504
#define WDMA_TIME_PARAMS 0x03050706
#define RDMA_TIME_PARAMS 0x03030504
#define __nand_bswap_constant_32(x) (x)
#endif

//#define CONFIG_MTD_NAND_GX3201_DMAMODE
#define CONFIG_GX320X_NAND_HWECC
#ifdef CONFIG_GX320X_NAND_HWECC
#define CONFIG_MTD_NAND_ECC4

#if defined(CONFIG_MTD_NAND_ECC4)
static struct nand_ecclayout nand_hw_eccoob = {
	.eccbytes = 28,
	.eccpos = {
		   /*32, 33, 34, 35, */36, 37, 38, 39,
		   40, 41, 42, 43, 44, 45, 46, 47,
		   48, 49, 50, 51, 52, 53, 54, 55,
		   56, 57, 58, 59, 60, 61, 62, 63},
	.oobfree = {
		{.offset = 2,
		 .length = 30}}
};
#define NAND_ECC_TYPE 4
#define NAND_ECC_SIZE_PER_SECTOR 7
#elif defined(CONFIG_MTD_NAND_ECC8)
static struct nand_ecclayout nand_hw_eccoob = {
	.eccbytes = 56,
	.eccpos = {
		   8,9,10,11,12,13,14,15,
		   16,17,18,19,20,21,22,23,
		   24,25,26,27,28,29,30,31,
		   32,33,34,35,36,37,38,39,
		   40,41,42,43,44,45,46,47,
		   48,49,50,51,52,53,54,55,
		   56,57,58,59,60,61,62,63 },
	.oobfree = {
		{.offset = 2,
		 .length = 6}}
};
#define NAND_ECC_TYPE 8
#define NAND_ECC_SIZE_PER_SECTOR 14
#elif defined(CONFIG_MTD_NAND_ECC26)
static struct nand_ecclayout nand_hw_eccoob = {
	.eccbytes = 184,
	.eccpos = {
		/*	0,1,2,3,4,5,6,7,
			8,9,10,11,12,13,14,15,
			16,17,18,19,20,21,22,23,
			24,25,26,27,28,29,30,31,
			32,33,34,35,36,37,38,39,*/
			40,41,42,43,44,45,46,47,
			48,49,50,51,52,53,54,55,
			56,57,58,59,60,61,62,63,
			64,65,66,67,68,69,70,71,
			72,73,74,75,76,77,78,79,
			80,81,82,83,84,85,86,87,
			88,89,90,91,92,93,94,95,
			96,97,98,99,100,101,102,103,
			104,105,106,107,108,109,110,111,
			112,113,114,115,116,117,118,119,
			120,121,122,123,124,125,126,127,
			128,129,130,131,132,133,134,135,
			136,137,138,139,140,141,142,143,
			144,145,146,147,148,149,150,151,
			152,153,154,155,156,157,158,159,
			160,161,162,163,164,165,166,167,
			168,169,170,171,172,173,174,175,
			176,177,178,179,180,181,182,183,
			184,185,186,187,188,189,190,191,
			192,193,194,195,196,197,198,199,
			200,201,202,203,204,205,206,207,
			208,209,210,211,212,213,214,215,
			216,217,218,219,220,221,222,223},
	.oobfree = {
		{.offset = 2,
		 .length = 10}}
};
#define NAND_ECC_TYPE 26
#define NAND_ECC_SIZE_PER_SECTOR 46
#else
#error "NAND ECC TYPE is not defined."
#endif
#endif

#ifndef NAND_ECC_TYPE
#define NAND_ECC_TYPE 4
#endif

/*static void dump_regs(volatile struct nand_regs *ctx)
{    
	printf("\ndump regs:\n");

}*/

/* in the early stage of NAND flash booting, printf() is not available */
//#define printf(fmt, args...)

#define WATI_READY_POLLED(_regs_, _bit_, _t_) do {\
	int sta,i = 0;\
	do {                                            \
		sta = (_regs_->status_reg1>>_bit_)&0x01; \
		i++;                                        \
		if (i > _t_){                                \
			printf("bit %d poll timeout.\n",_bit_);	\
			break;                                  \
		}											\
			}while(!(sta));                         \
			_regs_->status_reg1 = 1<<_bit_;         \
	} while(0);
#if 0
#define WATI_READY_POLLED(_regs_, _bit_, _t_) do {\
	int sta,i = 0;\
	do {                                            \
		sta = (_regs_->status_reg1>>_bit_)&0x01; \
			}while(!(sta));                         \
			_regs_->status_reg1 = 1<<_bit_;         \
	} while(0);
#endif
#define	NFC_EN(_ctx_)       {_ctx_->cfg_module |= 0xFF010000;}		// en NFC module
#define	NAND_EN(_ctx_)      {_ctx_->sel |= 0x1;}			// select NAND Flash
#define	NAND_DIS(_ctx_)     {_ctx_->sel &= 0xFFFFFFFE;}			// diselect NAND Flash
#define	FIFO_CLEAR(_ctx_)   {_ctx_->cfg_dma_ctrl |= (1<<28);}		// clear fifo

#define WAIT_OPERATION_POLLED(_reg_)		WATI_READY_POLLED(_reg_, 7, 100000)
#define WAIT_NAND_READY(_reg_)          	WATI_READY_POLLED(_reg_, 8, 100000)
#define WAIT_SEND_POLLED(_reg_)         	WATI_READY_POLLED(_reg_, 0, 100000)
#define WAIT_RECEIVE_POLLED(_reg_)    	 	WATI_READY_POLLED(_reg_, 1, 100000)
#define WAIT_DMA_POLLED(_reg_)          	WATI_READY_POLLED(_reg_, 23,100000)
#define WAIT_ECC_POLLED(_reg_)          	WATI_READY_POLLED(_reg_, 6, 100000)

static inline u32 WAIT_FIFO_EMPTY(volatile struct nand_regs *ctx)
{    
	u32 status = 0;
	u32 delay  = 100000;
	while (--delay) {
		status = ctx->status_reg1;
		if (((status >> 0x4) & 0x1))
			return 0;
	} 	
	return -1;
}
static inline int WAIT_FIFO_FULL(volatile struct nand_regs *ctx)
{
	u32 status = 0;
	u32 delay  = 100000;
	while (--delay) {
		status = ctx->status_reg1;
		if (!((status >> 0x4) & 0x1))
			return 0;
	}
	return -1;
}

static inline u32 ecc_config_value(struct nand_chip *dev, 
		u8 load, u8 decode, u8 start_new_ecc)
{
	struct nand_ecc_config config;

	config.type         = NAND_ECC_TYPE;
	//config.data_len     = dev->ecc->data_size;
	if(dev->ecc.size == 1024)
		config.data_len = 2;
	else
		config.data_len = 1;
	
	config.start_sector = 0;
	config.codes_per_sector = NAND_ECC_SIZE_PER_SECTOR;

	config.load   = load;
	config.decode = decode;
	config.start_new_ecc = start_new_ecc;

	return (config.data_len << 30)
		| (config.codes_per_sector << 16)
		| (config.type << 10)
		| (config.start_sector << 8)
		| (config.load << 2)
		| (config.decode << 1)
		| (config.start_new_ecc << 0);
}

#define write_cmd(_regs_, _cmd_) do {\
	_regs_->cmd_reg = _cmd_;   \
	while(!(_regs_->status_reg1 & (1<<7)));	\
	_regs_->status_reg1 = (1<<7 | 1<<17);		\
}while(0);
#define write_addr(_regs_, _addr_) do {  \
	_regs_->addr_reg = _addr_;     \
	while(!(_regs_->status_reg1 & (1<<7)));	\
		_regs_->status_reg1 = (1<<7 | 1<<17);		\
		}while(0);

//	printf("addr %x\n",_addr_);

static inline void write_data_32(volatile struct nand_regs *ctx,u32 wrdata)
{
	ctx->wrdata_fifo = wrdata;
}

/* Read 4 byte */
static inline u32 read_data_32(volatile struct nand_regs *ctx)
{
	WAIT_FIFO_FULL(ctx);
	return ctx->rddata_fifo;
}

/* Read status */
static inline u8 read_status(volatile struct nand_regs *ctx)
{
	ctx->ctl_receive = 0x02;
	WAIT_OPERATION_POLLED(ctx);
	return (ctx->status_reg1 >> 24);
}

static inline void read_data_bulk(volatile struct nand_regs*ctx, u8 *buf, size_t len)
{ 
	u32 *pbuf = (u32 *)buf;
	ctx->timing_sequence = TIME_PARAMS;   
	/* Most of the time, we expect to be dealing with word-aligned     
	 *
	 * multiples of 4 bytes, so optimise for that case. */
	if (((u32)pbuf & 3) == 0 && (len % 4) == 0) {
		ctx->ctl_receive = (len << 16) | 1;
		//ctx->cfg_ecc |= (1<<0);	//ecc start
		len /= 4;        

		while (len-- > 0){
			WAIT_FIFO_FULL(ctx);
			*(pbuf++)= ctx->rddata_fifo;
		}
		WAIT_RECEIVE_POLLED(ctx); 
	} 
}

static inline void read_data_bulk_with_dma(u8 *dp, size_t len)
{
    volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
    dma_addr_t rx_dmabuf = dma_map_single(dp, len, DMA_FROM_DEVICE);
	ctx->timing_sequence = RDMA_TIME_PARAMS;
	FIFO_CLEAR(ctx);
	ctx->cfg_dma_trans_startaddr = rx_dmabuf;
	ctx->cfg_dma_ctrl |= (1<<30);	//read by DMA
	ctx->cfg_dma_ctrl |= len;		//DMA len
	ctx->cfg_dma_ctrl |= (1<<31);	//enable DMA
	ctx->cfg_ecc |= (1<<0);			//ecc start
	ctx->ctl_receive = (len << 16) | 1;	//receive data len
	WAIT_RECEIVE_POLLED(ctx);
    WAIT_DMA_POLLED(ctx);
	ctx->cfg_dma_ctrl = 0x00000000;//diable DMA
	dcache_flush();
    dma_unmap_single((volatile void *)rx_dmabuf, len, DMA_FROM_DEVICE);
}

static void gx3201_nand_read_buf(struct mtd_info *mtd, u_char *buf, int len)
{
	//inti;
	//struct nand_chip *dev = mtd->priv;
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
#ifdef CONFIG_MTD_NAND_GX3201_DMAMODE
    if((((u32)buf&127)==0)&&(len>0)&&(len%128 == 0)) {
        read_data_bulk_with_dma(buf, len);
    } 
    else {
        read_data_bulk(ctx,buf, len);
    }
#else
    read_data_bulk(ctx,buf, len);
#endif

#ifdef CONFIG_GX320X_NAND_HWECC
    WAIT_ECC_POLLED(ctx);
#endif
	ctx->cfg_module &= ~(1<<17);
	//NAND_DIS(ctx);
}


static inline void write_data_bulk(volatile struct nand_regs *ctx, const u8 *dp, size_t len)
{
	//u32 i; 
	u32 j;
	//u32 data1,data2;
	int data1,data2;
	
	u32 *ip = (u32*) dp;
	FIFO_CLEAR(ctx);
	ctx->timing_sequence = TIME_PARAMS;
	ctx->status_reg2 = (len<<16);
	if((len % 4) == 0) {
		if (len <= 256) {
			data1 = 1;
			data2 = len >> 2;
		}
        else
        {
			data1 = (len >> 8);
			data2 = 64;
		}
        //for(i = 0; i < data1; i++) {
        data1 = (len >> 8) + ((len & 0xff) != 0);
		while(data1 > 0) {
			data2 = (len>256) ? 64 : (len >> 2);
			for(j = 0; j < data2;  j++) {
				while(ctx->status_reg1 & (1<<16));       //wait for fifo not full (0x18.16=0)
				ctx->wrdata_fifo = *ip;
				ip++;
			}
			len = len - (data2 << 2);
			data1--;
	    }
	}
}
static inline void write_data_bulk_with_dma(const u8 *dp, size_t len)
{    
    volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
    dma_addr_t tx_dmabuf;
    ctx->status_reg2 = (len<<16);
    tx_dmabuf = dma_map_single((void *)dp, len, DMA_TO_DEVICE);
	ctx->timing_sequence = WDMA_TIME_PARAMS;
    FIFO_CLEAR(ctx)	;
	ctx->cfg_dma_trans_startaddr = tx_dmabuf; //dma start addr
	ctx->cfg_dma_ctrl = len;//DMA write len
	ctx->cfg_dma_ctrl &= ~(1<<30);//write by DMA
	ctx->cfg_dma_ctrl |= (1<<31);//enable DMA
	WAIT_DMA_POLLED(ctx);
	ctx->cfg_dma_ctrl =	0x00000000;
    dma_unmap_single((volatile void *)tx_dmabuf, len, DMA_TO_DEVICE);
}

void gx3201_nand_write_buf(struct mtd_info *mtd, const u_char *buf, int len)
{	
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	//struct nand_chip *dev = mtd->priv;
	//ctx->cfg_module = 0x00000f1f;
	//ctx->cfg_module = 0x00030f1f;
	//ctx->status_reg1 = 0xff;
	//ctx->cfg_module |= (1<<17); //enable ecc_module
	//ctx->cfg_ecc = (dev->ecc.mode == NAND_ECC_HW) ? ecc_config_value(dev, 0, 0, 1) : 0;
#ifdef CONFIG_MTD_NAND_GX3201_DMAMODE
    if((((u32)buf&127)==0)&&(len>0)&&(len%128 == 0)) {
        write_data_bulk_with_dma(buf, len);
    } 
    else {
        write_data_bulk(ctx,buf, len);
    }
#else

#if 0
	if(len == 224){

		memset(buf,0xff,len);
	}
#endif
	write_data_bulk(ctx,buf, len);
#endif

	while(!(ctx->status_reg1 & (1<<0)));         //wait for tx data done (0x18.0=1)
    ctx->status_reg1 = 1<<0;                     //clear tx data done status
#ifdef CONFIG_NAND_DEBUG 
	int i;
	if(len == mtd->oobsize) {
		printf("\n--------write oob start--------\n");
		for(i = 0; i < len; i++)
			printf("%2.2x ", buf[i]);
		printf("\n--------write oob end--------\n");
	}
#endif
}
/* 
select chip */
static void gx3201_nand_select_chip(struct mtd_info *mtd, int chip)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	NAND_EN(ctx);
}
static int gx3201_nand_inithw(volatile struct nand_regs *ctx)
{ 
	//volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	int i;

	ctx->cfg_module = 0x00010000;//enable nand module
	ctx->cfg_module =  0x00010f1f;
#ifdef CONFIG_GX320X_NAND_HWECC
	//ctx->cfg_module |= (1<<17);  //ecc module disable.
#endif

	ctx->timing_sequence = TIME_PARAMS_8;  
	ctx->cfg_dma_waittime = 5400000;
	
	/* It should be reset when flash is started      
	 * at first time. 
	 */
	
for(i= 0; i < CONFIG_SYS_MAX_NAND_DEVICE;i++) {
	
		ctx->sel |= 1 << i; //select chip
		write_cmd(ctx,NAND_CMD_RESET);
		WAIT_NAND_READY(ctx);
		NAND_DIS(ctx);
	} 
	return 0;
}


/*gx3200_nand_hwcontrol * 
* Issue command and address cycles to the chip*/
/* Select the chip by setting nCE to low */
#define NAND_CTL_SETNCE		1
/* Deselect the chip by setting nCE to high */
#define NAND_CTL_CLRNCE		2
/* Select the command latch by setting CLE to high */
#define NAND_CTL_SETCLE		3
/* Deselect the command latch by setting CLE to low */
#define NAND_CTL_CLRCLE		4
/* Select the address latch by setting ALE to high */
#define NAND_CTL_SETALE		5
/* Deselect the address latch by setting ALE to low */
#define NAND_CTL_CLRALE		6
static void gx3201_nand_hwcontrol(struct mtd_info *mtd, int cmd,u32 ctrl)
{
	return;
}

static int gx3201_nand_wait_ready(struct mtd_info *mtd, struct nand_chip *chip)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
    int state = chip->state;

    WAIT_NAND_READY(ctx);

	if ((state == FL_ERASING) && (chip->options & NAND_IS_AND))
		chip->cmdfunc(mtd, NAND_CMD_STATUS_MULTI, -1, -1); /* 0x71 */
	else	
		chip->cmdfunc(mtd, NAND_CMD_STATUS, -1, -1); /* 0x70 */
	if(read_status(ctx) & 0x1) {
		return NAND_STATUS_FAIL;
	} 
	return 0;
}

/* over-ride the standard functions for a little more speed. We can
 * use read/write block to move the data buffers to/from the controller
*/
static u8 gx3201_nand_read_byte (struct mtd_info *mtd)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;

    ctx->timing_sequence = TIME_PARAMS_8;
	/* Config read count and start read. */
    ctx->ctl_receive =0x00010001;
	WAIT_FIFO_FULL(ctx);
    return ctx->rddata_fifo;
}

static void gx3201_nand_command (struct mtd_info *mtd, unsigned command, int column, int page_addr)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	struct nand_chip *this = mtd->priv;
	NAND_EN(ctx);
	/* Begin command latch cycle */
	this->cmd_ctrl (mtd,NAND_CTL_SETCLE, 0);	
	/*
	 * Write out the command to the device.	 
	 */
	
 if ((command == NAND_CMD_READ1) 
 	        || (command == NAND_CMD_READOOB)  
			/*NOTE: using 0x00 instead, since 0x50 not supported on ST Nand chips */
			|| (command == NAND_CMD_READ0)) {
		if (mtd->writesize == GX3201_NAND_256_PAGESIZE 
				&& column >= GX3201_NAND_256_PAGESIZE) {           
			/* 256B page */
			column -= GX3201_NAND_256_PAGESIZE;
			write_cmd(ctx, NAND_CMD_READOOB);
		}
		else if (mtd->writesize == GX3201_NAND_512_PAGESIZE 
				&& column >= GX3201_NAND_256_PAGESIZE) {         
			/* 512B page */
			if (column < GX3201_NAND_512_PAGESIZE) {
				column -= GX3201_NAND_256_PAGESIZE; 
				write_cmd(ctx, NAND_CMD_READ1);
			} 
			else {
				column -= GX3201_NAND_512_PAGESIZE;
				write_cmd(ctx, NAND_CMD_READOOB);
			}
		}
		else {    
			/* 2KB page */
			write_cmd(ctx, NAND_CMD_READ0);           
			/* correct column for ST NAND chips */
			if (command == NAND_CMD_READOOB) {    
				// 0x50 
				column = mtd->writesize;
				ctx->timing_sequence = TIME_PARAMS;
			}
		}
	}
	else if (command == NAND_CMD_SEQIN) {     
		// 0x80
		if(mtd->writesize == GX3201_NAND_512_PAGESIZE) {
		
			int readcmd;
			if (column >= mtd->writesize) {				
				/* OOB area */
				column -= mtd->writesize;
				readcmd = NAND_CMD_READOOB;
			}
			else if (column < GX3201_NAND_256_PAGESIZE) {
				/* First GX3200_NAND_256_PAGESIZE bytes --> READ0 */
				readcmd = NAND_CMD_READ0;

			}
			else {
				column -= GX3201_NAND_256_PAGESIZE;	
				readcmd = NAND_CMD_READ1;
			}
			write_cmd(ctx, readcmd);
		}
		write_cmd(ctx, command);
	} 
	else {
		write_cmd(ctx, command);
	}
	
	this->cmd_ctrl (mtd,NAND_CTL_CLRCLE, 0);
	
	if (column != -1 || page_addr != -1) {
		this->cmd_ctrl (mtd,NAND_CTL_SETALE, 0);	
		/* Serially input address */
		if (column != -1) {
			if (mtd->writesize == GX3201_NAND_2K_PAGESIZE || mtd->writesize == GX3201_NAND_4K_PAGESIZE) {                
				/* 2KB page */
				write_addr(ctx, (column & 0xFF));
				write_addr(ctx, ((column >> 8) & 0xFF));
			}
			else if (mtd->writesize == GX3201_NAND_512_PAGESIZE) {               
				/* 512B page */
				write_addr(ctx, column);
			}
			else {               
				/* for nand chip read id */
				write_addr(ctx, column);
			}
		}
		if (page_addr != -1) {
			write_addr(ctx, (__u8) (page_addr & 0xff));
			write_addr(ctx, (__u8) ((page_addr >> 8) & 0xff));
			if ((this->chip_shift > 27) &&  // 28?
					(
						(mtd->writesize == GX3201_NAND_2K_PAGESIZE) ||
						(mtd->writesize == GX3201_NAND_4K_PAGESIZE)
					)
				) {                
				/* address for overside A12 ~ A27 */
				write_addr(ctx, (__u8) ((page_addr >> 16) & 0xff));
			} 
			else if((this->chip_shift > 25) && 
					(mtd->writesize == GX3201_NAND_512_PAGESIZE)) {               
				/* address for overside A9 ~ A24 */
				write_addr(ctx, (__u8) ((page_addr >> 16) & 0xff));
			}
			if ((this->chip_shift > 35) && 
				(mtd->writesize == GX3201_NAND_2K_PAGESIZE)) {			
				/* address for overside A28 ~ A35 */
				write_addr(ctx, (__u8) ((page_addr >> 24) & 0x0f));
			}
			else if ((this->chip_shift > 32) && 
				(mtd->writesize == GX3201_NAND_512_PAGESIZE)) {               
				/* address for overside A25 ~ A32 */
				write_addr(ctx, (__u8) ((page_addr >> 24) & 0x0f));
			}
		}
		this->cmd_ctrl (mtd,NAND_CTL_CLRALE, 0);
	}	
	/*
	 * program and erase have their own busy handlers 	 
	 * status and sequential in needs no delay.	
	 */
	switch (command) {
		case NAND_CMD_PAGEPROG: /* 0x10 */
		case NAND_CMD_ERASE1:
		case NAND_CMD_ERASE2:
		case NAND_CMD_SEQIN:	/* 0x80 */
		case NAND_CMD_STATUS:	/* 0x70 */
		case NAND_CMD_DEPLETE1:
			return;
			/*
			 * read error status 
			 * commands require only a short delay		 
			 */
		case NAND_CMD_STATUS_ERROR:
		case NAND_CMD_STATUS_ERROR0:
		case NAND_CMD_STATUS_ERROR1:
		case NAND_CMD_STATUS_ERROR2:
		case NAND_CMD_STATUS_ERROR3:
			udelay(this->chip_delay);
			return;
		case NAND_CMD_RESET:
		//case NAND_CMD_PAGEPROG: /* already waited./
		//case NAND_CMD_ERASE2:
			WAIT_NAND_READY(ctx);
			return;
		case NAND_CMD_RNDOUT: 
			if ((mtd->writesize == GX3201_NAND_2K_PAGESIZE)||(mtd->writesize == GX3201_NAND_4K_PAGESIZE)
				) {                
				/* 2K pages */
				/* No ready / busy check necessary */
				write_cmd(ctx, NAND_CMD_RNDOUTSTART);
		} 
		return;
		
		case NAND_CMD_READ0:
		case NAND_CMD_READOOB:
			//printf("%s switch NAND_CMD_READOOB. \n",__FUNCTION__);
		if ( (mtd->writesize == GX3201_NAND_2K_PAGESIZE) || (mtd->writesize == GX3201_NAND_4K_PAGESIZE)
			) {
			/* for nand chip type about 2K pages */
			/* No ready / busy check necessary */
			write_cmd(ctx, NAND_CMD_READSTART);
			WAIT_NAND_READY(ctx);
		}
		return;
		default:
			printf("%s switch default. \n",__FUNCTION__);
		return;
	}		
	
	/* Apply this short delay always to ensure that we do wait tWB in
	 * any case on any machine. 
	 */
	//udelay(100);
	return;
}

#ifdef CONFIG_GX320X_NAND_HWECC
void gx3201_nand_enable_hwecc(struct mtd_info *mtd, int mode)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	struct nand_chip *dev = mtd->priv;

	debugX(1, "gx3201_nand_enable_hwecc(%p, %d)\n", mtd, mode);
    //ctx->cfg_module &= ~(1<<16);
    //ctx->cfg_module |= (1<<16);
	ctx->cfg_module |= (1<<17);

	if (mode == NAND_ECC_WRITE) {  
		ctx->cfg_ecc = (dev->ecc.mode == NAND_ECC_HW) ? ecc_config_value(dev, 0, 0, 1) : 0;
	} 
	else if (mode == NAND_ECC_READ) {   
		ctx->cfg_ecc = (dev->ecc.mode == NAND_ECC_HW) ? ecc_config_value(dev, 0, 1, 1) : 0;
	}
}

static int gx3201_nand_correct_data(struct mtd_info *mtd, u_char *dat,
		u_char *sec_pos, u_char *calc_ecc)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	volatile struct gx_nand_wrong_location_regs *ctx_wrong_location = (struct gx_nand_wrong_location_regs *)(GX3201_NAND_VIRTURL_BASE_ADDR + WRONG_LOCATION_REG_OFFSET);
	struct nand_chip *this = mtd->priv;

	u32 sector_nr = *sec_pos;
    u32 nbytes = this->ecc.size;
    u32 ecc_status;
	u32 local[16];
	u32 i;
    //u32 local1, local2, local3, local4;
    u32 err_num;
    u32 wrong_bit, wrong_byte;
    int ret = 0;

	 switch(sector_nr) {
        case 0:
            ecc_status = ctx->ecc_status & 0xff;
            break;
        case 1:
            ecc_status = (ctx->ecc_status >> 8) & 0xff;
            break;
        case 2:
            ecc_status = (ctx->ecc_status >> 16) & 0xff;
            break;
        case 3:
            ecc_status = (ctx->ecc_status >> 24) & 0xff;
            break;
        default:
            printk("sector number exceed normal!\n");
            ret = -1;
            goto exit;
    }

	/* Data_wrong bit and can_correct bit has been set. */
    if ((ecc_status & 0x1) == 0) {
        ret = 0;
        goto exit;
    }

    if (((ecc_status >> 1) & 0x1) == 0x0) {
        // Alas, it is uncorrectable.
        //printk("ecc uncorrectable\n");		//delete by huangjb 20121219
        //dump_regs(dev);
        //ret = -1;
        ret = 0;
        goto exit;
    }

    err_num = (ecc_status >> 2) & 0x1F;
    if (err_num == 0) {
        ret = 0;
        goto exit;
    }

	for(i=0;i<16;i++)
		local[i] = ctx_wrong_location->ecc_wrong_location[sector_nr][i];
#if 0
#define NAND_ECC_WRONG_LOCATION(_i_) do{\
	local1 = ctx_wrong_location->ecc_wrong_location[_i_][0];\
    local2 = ctx_wrong_location->ecc_wrong_location[_i_][1];\
    local3 = ctx_wrong_location->ecc_wrong_location[_i_][2];\
    local4 = ctx_wrong_location->ecc_wrong_location[_i_][3];\
}while(0)

	switch(sector_nr) {
        case 0:
            NAND_ECC_WRONG_LOCATION(0);
            break;
        case 1:
            NAND_ECC_WRONG_LOCATION(1);
            break;
        case 2:
            NAND_ECC_WRONG_LOCATION(2);
            break;
        case 3:
            NAND_ECC_WRONG_LOCATION(3);
            break;
        default:
            ret = -1;
            goto exit;
    }
#endif
#define NAND_ECC_FIX_DATA(_reg_, _i_, _j_) do {\
    wrong_bit = (_reg_ >> _i_) & 0xF;\
    wrong_byte = (_reg_>> _j_) & 0x3FF;\
    if (wrong_byte < nbytes) {\
        dat[wrong_byte] ^= (1<<wrong_bit);\
    }\
}while(0)
    for (i = 0; i < err_num; i++)
    {
    	NAND_ECC_FIX_DATA(local[i/2], (12 + (16*((i+1)&0x1))), ((i+1)&0x1)*16);
		printk("ecc repair ok.\n");
    }
#if 0
	switch (err_num) {
        case 8:
            NAND_ECC_FIX_DATA(local4, 12, 0);
        case 7:
            NAND_ECC_FIX_DATA(local4, 28, 16);
        case 6:
            NAND_ECC_FIX_DATA(local3, 12, 0);
        case 5:
            NAND_ECC_FIX_DATA(local3, 28, 16);
        case 4:
            NAND_ECC_FIX_DATA(local2, 12, 0);
        case 3:
            NAND_ECC_FIX_DATA(local2, 28, 16);
        case 2:
            NAND_ECC_FIX_DATA(local1, 12, 0);
        case 1: //1 error.
            NAND_ECC_FIX_DATA(local1, 28, 16);
            break;
        default:
            ret = -1;
            goto exit;
    }
	printk("ecc repair ok.\n")
#endif
	;
	 //repair ok
    ret = 0;
exit:
    //dump_regs(dev);
    return ret;
}
#undef NAND_ECC_WRONG_LOCATION
#undef NAND_ECC_FIX_DATA

static int gx3201_nand_calculate_ecc(struct mtd_info *mtd, const u_char *dat,
		u_char *ecc)
{
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	volatile struct gx_nand_ecc_regs *ctx_ecc_code = (struct gx_nand_ecc_regs *)(GX3201_NAND_VIRTURL_BASE_ADDR + ECC_REG_OFFSET);
	struct nand_chip *this = mtd->priv;
	u32 eccbytes = this->ecc.layout->eccbytes;
    u32 *ecc_code = (u32 *)ecc;

	if ((mtd->writesize == GX3201_NAND_256_PAGESIZE) ||
            (mtd->writesize == GX3201_NAND_512_PAGESIZE)) {
        return 0;
    }
	WAIT_ECC_POLLED(ctx);
    switch(eccbytes)
    {
    	case 212:
            ecc_code[52] = (ctx_ecc_code->ecc_code[3][10]);
			ecc_code[51] = (ctx_ecc_code->ecc_code[3][9]);
            ecc_code[50] = (ctx_ecc_code->ecc_code[3][8]);
			ecc_code[49] = (ctx_ecc_code->ecc_code[3][7]);
            ecc_code[48] = (ctx_ecc_code->ecc_code[3][6]);
			ecc_code[47] = (ctx_ecc_code->ecc_code[3][5]);
            ecc_code[46] = (ctx_ecc_code->ecc_code[3][4]);
    	case 184:
			ecc_code[45] = (ctx_ecc_code->ecc_code[3][3]);
            ecc_code[44] = (ctx_ecc_code->ecc_code[3][2]);
			ecc_code[43] = (ctx_ecc_code->ecc_code[3][1]);
            ecc_code[42] = (ctx_ecc_code->ecc_code[3][0]);
			ecc_code[41] = (ctx_ecc_code->ecc_code[2][13]);
            ecc_code[40] = (ctx_ecc_code->ecc_code[2][12]);
			ecc_code[39] = (ctx_ecc_code->ecc_code[2][11]);
            ecc_code[38] = (ctx_ecc_code->ecc_code[2][10]);
			ecc_code[37] = (ctx_ecc_code->ecc_code[2][9]);
            ecc_code[36] = (ctx_ecc_code->ecc_code[2][8]);
			ecc_code[35] = (ctx_ecc_code->ecc_code[2][7]);
            ecc_code[34] = (ctx_ecc_code->ecc_code[2][6]);
			ecc_code[33] = (ctx_ecc_code->ecc_code[2][5]);
            ecc_code[32] = (ctx_ecc_code->ecc_code[2][4]);
			ecc_code[31] = (ctx_ecc_code->ecc_code[2][3]);
            ecc_code[30] = (ctx_ecc_code->ecc_code[2][2]);
			ecc_code[29] = (ctx_ecc_code->ecc_code[2][1]);			
            ecc_code[28] = (ctx_ecc_code->ecc_code[2][0]);
			ecc_code[27] = (ctx_ecc_code->ecc_code[1][13]);
            ecc_code[26] = (ctx_ecc_code->ecc_code[1][12]);
			ecc_code[25] = (ctx_ecc_code->ecc_code[1][11]);
            ecc_code[24] = (ctx_ecc_code->ecc_code[1][10]);
			ecc_code[23] = (ctx_ecc_code->ecc_code[1][9]);
            ecc_code[22] = (ctx_ecc_code->ecc_code[1][8]);
			ecc_code[21] = (ctx_ecc_code->ecc_code[1][7]);
		case 84:
            ecc_code[20] = (ctx_ecc_code->ecc_code[1][6]);
			ecc_code[19] = (ctx_ecc_code->ecc_code[1][5]);
            ecc_code[18] = (ctx_ecc_code->ecc_code[1][4]);
			ecc_code[17] = (ctx_ecc_code->ecc_code[1][3]);
            ecc_code[16] = (ctx_ecc_code->ecc_code[1][2]);
			ecc_code[15] = (ctx_ecc_code->ecc_code[1][1]);
            ecc_code[14] = (ctx_ecc_code->ecc_code[1][0]);
        case 56:
			
			ecc_code[13] = (ctx_ecc_code->ecc_code[0][13]);
            ecc_code[12] =(ctx_ecc_code->ecc_code[0][12]);
            ecc_code[11] =(ctx_ecc_code->ecc_code[0][11]);
            ecc_code[10] =(ctx_ecc_code->ecc_code[0][10]);
            ecc_code[9] = (ctx_ecc_code->ecc_code[0][9]);
            ecc_code[8] = (ctx_ecc_code->ecc_code[0][8]);
			ecc_code[7] = (ctx_ecc_code->ecc_code[0][7]);
        case 28:
            ecc_code[6] = (ctx_ecc_code->ecc_code[0][6]);
            ecc_code[5] = (ctx_ecc_code->ecc_code[0][5]);
            ecc_code[4] = (ctx_ecc_code->ecc_code[0][4]);
            ecc_code[3] = (ctx_ecc_code->ecc_code[0][3]);
            ecc_code[2] = (ctx_ecc_code->ecc_code[0][2]);
	    	ecc_code[1] = (ctx_ecc_code->ecc_code[0][1]);
            ecc_code[0] = (ctx_ecc_code->ecc_code[0][0]);
            break;
        default:
            break;
    }
	ctx->cfg_module &= ~(1<<17);				//close ecc.
	debugX(1, "gx3200_nand_calculate_hwecc(%p,): 0x%02x 0x%02x 0x%02x\n",
			mtd , ecc_code[0], ecc_code[1], ecc_code[2]);

	return 0;
}
static int gx3201_nand_read_oob(struct mtd_info *mtd, struct nand_chip *chip,
			     int page, int sndcmd)
{
	int i;
	//u32 ecc_code[16];
	u32 ecc_code[224];
	struct nand_chip *dev = mtd->priv;
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	u32 eccbytes = chip->ecc.layout->eccbytes;
	ctx->status_reg1 = 0x00ffffff;
	
	if (sndcmd) {

		chip->cmdfunc(mtd, NAND_CMD_READOOB, 0, page);
		sndcmd = 0;
	}
	FIFO_CLEAR(ctx);
	ctx->cfg_ecc = (dev->ecc.mode == NAND_ECC_HW) ? ecc_config_value(dev, 1, 1, 0) : 0;
	ctx->ctl_receive = (mtd->oobsize << 16)|(eccbytes<<8)|1;
	for(i = 0; i < (mtd->oobsize/4); i++) {
		WAIT_FIFO_FULL(ctx);
        ecc_code[i] = ctx->rddata_fifo;
    }
	WAIT_RECEIVE_POLLED(ctx);
    //NAND_DIS(ctx);
#ifdef CONFIG_NAND_DEBUG
	u8 *buf = (u8 *)(ecc_code);
	printf("in fun %s line %d\n",__FUNCTION__,__LINE__);
	printk("\n--------read oob start--------\n");
	for(i = 0; i < mtd->oobsize; i++) 
		printk("%2.2x ", buf[i]);
	printk("\n--------read oob end--------\n");
#endif
	memcpy(chip->oob_poi, ecc_code, mtd->oobsize);

	return sndcmd;
}

#endif

int board_nand_init(struct nand_chip *nand)
{

	debugX(1, "board_nand_init()\n");

	/* initialize hardware */
	volatile struct nand_regs *ctx= (struct nand_regs*)GX3201_NAND_VIRTURL_BASE_ADDR;
	/* initialize nand_chip data structure */
	//nand->IO_ADDR_R = 0x01038000;

	//nand->IO_ADDR_W = 0x01038000;

	/* read_buf and write_buf are default */
	/* read_byte and write_byte are default */

	/* hwcontrol always must be implemented */
	nand->cmd_ctrl    = gx3201_nand_hwcontrol;
	nand->cmdfunc     = gx3201_nand_command;
	//nand->dev_ready   = gx3200_dev_ready;
	nand->read_byte   = gx3201_nand_read_byte;
	nand->select_chip = gx3201_nand_select_chip;
	nand->read_buf    = gx3201_nand_read_buf;
	nand->write_buf   = gx3201_nand_write_buf;
	//nand->verify_buf  = GX3200_nand_verifybuf;
	nand->waitfunc    = gx3201_nand_wait_ready;

#ifdef CONFIG_GX320X_NAND_HWECC

	nand->ecc.hwctl     = gx3201_nand_enable_hwecc;
	nand->ecc.calculate = gx3201_nand_calculate_ecc;
	nand->ecc.correct   = gx3201_nand_correct_data;
	nand->ecc.layout    = &nand_hw_eccoob;
	nand->ecc.mode      = NAND_ECC_HW;
	nand->ecc.size      = ECC_SECTOR_SIZE_512;
	nand->ecc.bytes     = NAND_ECC_SIZE_PER_SECTOR;
	nand->ecc.read_oob  = gx3201_nand_read_oob;
#else
	//nand->ecc.mode = NAND_ECC_SOFT;
	nand->ecc.mode = NAND_ECC_NONE;

#endif

#ifdef CONFIG_S3C2410_NAND_BBT

	nand->options = NAND_USE_FLASH_BBT;

#else

	nand->options = 0;

#endif

	gx3201_nand_inithw(ctx);
#if 0
	// Nand ctroller module enable.
	NAND_MODULE_EN(nand->IO_ADDR_W);

	// config time paramters.
	NAND_CFG_TIME(nand->IO_ADDR_W);

	/* Reset the TX and RX FIFO */
	*(volatile __u32*)(nand->IO_ADDR_W + NAND_CFG_MODULE)  |= (1 << 18);
#ifdef CONFIG_GX3200_NAND_HWECC
	*(volatile __u32*)(nand->IO_ADDR_W + NAND_CFG_MODULE)  |= (1 << 17); //enable ecc
#endif

	// 配置接收发送FIFO门限: 64Bytes max */
	*(volatile __u32*)(nand->IO_ADDR_W + NAND_CFG_DATAFIFO) = 0;
	*(volatile __u32*)(nand->IO_ADDR_W + NAND_CFG_DATAFIFO)|= (0x3F << 0);
	*(volatile __u32*)(nand->IO_ADDR_W + NAND_CFG_DATAFIFO)|= (0x3F << 16);

	//注意大小端的处理.
	NAND_RW_DIR(0, nand->IO_ADDR_W);

	/* Reset the datafifo */
	// *(volatile __u32*)(nand->IO_ADDR_W+ NAND_CFG_MODULE) |= (1 << 18);   
#endif
	debugX(1, "end of nand_init\n");

	return 0;
}

