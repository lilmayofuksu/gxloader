/*****************************************
  Copyright (c) 2003-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#include "stdio.h"
#include "string.h"

#include "io.h"
#include "util.h"
#include "gx_api.h"
#include "config.h"
#include "gxhwlib_registers.h"

#include "flash.h"
#include "sflash.h"
#include "rtc.h"

#if 0
#define SFLASH_DBG(...)                printf( __VA_ARGS__)
#else
#define SFLASH_DBG(...)
#endif
//
// Serial Flash model information
//

struct spi_flash_info s_sflash_info = { -1, NULL, NULL };

//
// Serial Flash operations
//

extern sflash_op_t g_sflash_op_gx;

//
// Serial Flash functions
//
void sflash_commandops(unsigned int cmd)
{
	spi_sendcommand(cmd);

	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	spi_start_work();
	spi_csoutput_disable();
}

/* 
 *read status1 using command 0x05
 */
int sflash_readstatus1(void)
{
	unsigned char data;

	spi_sendcommand(GX_CMD_RDSR1);

	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	spi_start_work();
	sflash_writeb(0);
	spi_start_work();

	data = sflash_readb();
	spi_csoutput_disable();

	return data;
}

/* 
 *read status2 using command 0x35, which is named reg_config in some company such as spansion
 */
int sflash_readstatus2(void)
{
	unsigned char data;

	spi_sendcommand(GX_CMD_RDSR2);

	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	
	spi_start_work();
	sflash_writeb(0);
	spi_start_work();

	data = sflash_readb();
	spi_csoutput_disable();

	return data;
}

// Write the 8-bit/16-bit device status register. in Spansion Inc, reg_config + reg_status(8 bits) 
// = reg_status(16bits) such as Winbond Inc
int sflash_writestatus(unsigned char* wbuf, unsigned int wbuf_len)
{
	unsigned int i;
	unsigned char tx_buf [3] = {GX_CMD_WRSR, 0,0 };
	int status;

	tx_buf [1] = (unsigned char)(*wbuf++);
	
	if(wbuf_len > 2) 
		return -1;

	if(wbuf_len == 2) 
		tx_buf [2] = (unsigned char)(*wbuf++);

	sflash_commandops(GX_CMD_WREN);

	spi_csoutput_enable(SPI_CS_OUTPUT_VALID, SPI_CS_LOW_OUTPUT);
	for(i = 0;i < wbuf_len + 1;i++)
	{
		spi_sendcommand(tx_buf[i]);
		spi_start_work();
	}
	spi_csoutput_disable();

	do {
		status = sflash_readstatus1();
	} while (status & GX_STAT_WIP);

	return 0;
}

//
// Common Functions
// 

static unsigned int sflash_getsize(void)
{
	sflash_db_t *pdb = s_sflash_info.pdb;

	return pdb ? pdb->size : 0;
}

static int sflash_readdata(unsigned int addr, unsigned char *data, unsigned int len)
{
	sflash_op_t *pop = s_sflash_info.pop;
	sflash_db_t *pdb = s_sflash_info.pdb;

	if (addr > pdb->size)
		return -1;
	else if(pop)
		return pop->readl(pdb, addr, data, len);
	else
		return -1;
}

// 
// Advanced Functions
//

#ifdef CONFIG_ENABLE_FULLFUNCTION

int sflash_calcblock(unsigned int addr, unsigned int *pstart, unsigned int *pend)
{
	int i;
	unsigned int start = 0, end = 0;
	sflash_db_t *pdb = s_sflash_info.pdb;

	*pend = 0;
	*pstart = 0;

	if (s_sflash_info.index >= 0) {
		for (i = 0; i < pdb->nsector; ++i) {
			end += pdb->sectorsize;
			if (addr >= start && addr < end) {
				*pstart = start;
				*pend = end;
				return 0;
			}
			start += pdb->sectorsize;
		}
	}

	return -1;
}

static void sflash_chiperase(void)
{
	sflash_op_t *pop = s_sflash_info.pop;
	sflash_db_t *pdb = s_sflash_info.pdb;

	if (pop) 
	{
		pop->chiperase(pdb);
	}
}

static void sflash_erasedata(unsigned int addr, unsigned int len)
{
	unsigned int block_start, erase_count;
	
	sflash_op_t *pop = s_sflash_info.pop;
	sflash_db_t *pdb = s_sflash_info.pdb;

	if (pop) 
	{
		block_start = (addr / pdb->sectorsize) * pdb->sectorsize;
		erase_count = (addr + len) - block_start;
		while(erase_count > 0){
			if (erase_count < pdb->sectorsize) {
				erase_count = pdb->sectorsize;
			}
			pop->sectorerase(pdb, block_start);
			block_start += pdb->sectorsize;
			erase_count -= pdb->sectorsize;

		}
	}
}

static int sflash_pageprogram(unsigned int addr, unsigned char *data, 
		unsigned int len)
{
	sflash_op_t *pop = s_sflash_info.pop;
	sflash_db_t *pdb = s_sflash_info.pdb;

	if (pop) 
	{
		pop->pageprogram(pdb, addr, data, len);
	}
	return 0;
}

static int sflash_write_protect_mode(void)
{
	sflash_db_t *pdb = s_sflash_info.pdb;

	if(pdb->param == 0)
		return -1;

	if((pdb->param & WP_BOTTOM) == WP_BOTTOM)
		return WP_BOTTOM;
	else if((pdb->param & WP_TOP) == WP_TOP)
		return WP_TOP;
	else
		return -1;
}

static int sflash_write_protect_status(void)
{
	int ret = 0;
	int status = 0;

	status = sflash_readstatus1();

	ret = ((status >> 2) & 0x7) | ((status >> 3) & 0x8);
	if (ret) 
		return STATUS_LOCK;
	else
		return STATUS_UNLOCK;
}

//-----------------------------------------------------------------------------
/*
 * first of all, init reg_config which sets bit TBPROT = 1 for Spansion spi
 * reg_config [NA  NA TBPROT NA BPNV TBPARM QUAD FREEZE]
 */
void sflash_write_protect_lock_spansion_pre(void)
{
	unsigned char dev_status[2] = {0x0};

	dev_status[0]  = sflash_readstatus1();

	dev_status[1]  = sflash_readstatus2();
#if 1
	//test
	printf("###dev_status[0] = 0x%x dev_status[1] = 0x%x \n",
			dev_status[0], dev_status[1]);
#endif
	dev_status[1] &= ~0x7c;
	dev_status[1] |= (1 << 5);

	sflash_writestatus(dev_status, 2);
}


// lock the flash start from address of 0 to protect_addr.
static int sflash_write_protect_lock(unsigned int protect_addr)
{
	unsigned int i, mfid,  mode=0;
	unsigned int tb_flag, flashsize;
	unsigned char dev_status, tb = 0, bp3 = 0, bp2_bp0 = 0x0;

	sflash_db_t *pdb = s_sflash_info.pdb;
	//TODO:check block aligned.

	mode      = sflash_write_protect_mode();
	flashsize = sflash_getsize();

	tb_flag   = 0;
	mfid      = pdb -> deviceid >> 16;
	switch(mfid){
		case 0x1c://For EON (mfid = 0x1c) spi flash, bit tb 0 mode bottom 1 mode top
			if(pdb -> deviceid == 0x1c7015)
				tb_flag = 1;
			break;
		case 0x01://For Spansion (mfid = 0x01) spi flash, set TBPROT = 1 in reg_config
			sflash_write_protect_lock_spansion_pre();
			break;
		default:
			tb_flag = 1;
			break;
	}

	if(0x0 == protect_addr){
		bp3          = 0x0;
		bp2_bp0      = 0x0;
		tb           = 0x0;
	}
	else if(flashsize <= protect_addr){
		bp3          = 0x1;
		bp2_bp0      = 0x7;
		tb           = tb_flag;
	}
	else{
		if( WP_BOTTOM == mode ){

			SFLASH_DBG("\nthe default protect mode is: bottom forward. \n");
			for(i = 0; i < pdb->count; i++){

				if( tb_flag == pdb->prange[i].tb){
					if(pdb->prange[i].range.len <= protect_addr){
						bp3          = pdb->prange[i].sec;
						tb           = pdb->prange[i].tb;
						bp2_bp0      = pdb->prange[i].bp;
						SFLASH_DBG("\nbp3 = %d tb = %d bp2_bp0 =%d \n", bp3, tb, bp2_bp0);
					}
					else
						break;
				}
			}	
		}
		else if( WP_TOP == mode ){//top forward
			SFLASH_DBG("the flash only support top lock mode\n");	

			for(i = 0; i < pdb->count; i++){
				if( tb_flag == pdb->prange[i].tb ){
					if((pdb->prange[i].range.start - 
								pdb->prange[i].range.len) 
							>= protect_addr){
						bp3          = pdb->prange[i].sec;
						tb           = pdb->prange[i].tb;
						bp2_bp0      = pdb->prange[i].bp;
					}
					else
						break;
				}
			}	
		}	
		else
		{
			printf("Not support write protect\n");
			return -1;
		}
	}

	SFLASH_DBG("bp2_bp0=0x%x\n",bp2_bp0);

	dev_status  = sflash_readstatus1();
	SFLASH_DBG("dev_status=0x%x\n", dev_status);

	dev_status &=~0x7c;
	dev_status |=((bp2_bp0<<2) | (tb << 5 ) | ( bp3 <<6) | (1<<7));
	SFLASH_DBG("the lock value that will be write is 0x%x\n",dev_status);

	sflash_writestatus(&dev_status, 1);

#if 1
	unsigned char dev_status1[2] = {0x0};

	dev_status1[0]  = sflash_readstatus1();

	dev_status1[1]  = sflash_readstatus2();

	//test
	printf("dev_status1[0] = 0x%x dev_status1[1] = 0x%x \n",
			dev_status1[0], dev_status1[1]);
#endif
	return 0;
}
//-----------------------------------------------------------------------------
// unlock the flash start from address of 0 to flashsize-1.
static int sflash_write_protect_unlock(void)
{
	return sflash_write_protect_lock(0);
}

static void sflash_calcblockrange(unsigned int addr, unsigned int len, unsigned int *pstart, unsigned int *pend)
{
	unsigned int dummy;

	if (sflash_calcblock(addr, pstart, &dummy) == 0)
		if (sflash_calcblock(addr + len - 1, &dummy, pend) == 0)
			return ;
}

#endif

//
// Test functions
//

// return 0 or positive value if serial flash found, otherwise negative value
static int sflash_init(int verbose)
{

	__raw_writel(SFLASH_CONTROL_VALUE, REG_BASE_SPIFLASH + SFLA_SPI_CR);

	g_sflash_op_gx.detect(&s_sflash_info.pop, 
			&s_sflash_info.pdb, verbose);

	return s_sflash_info.index;
}

struct flash_op gxflash_spi_ops =
{
	.init                = sflash_init,
	.readdata            = sflash_readdata,
	.getsize             = sflash_getsize,
#ifdef CONFIG_ENABLE_FULLFUNCTION
	.write_protect_mode  = sflash_write_protect_mode,
	.write_protect_status= sflash_write_protect_status,
	.write_protect_lock  = sflash_write_protect_lock,
	.write_protect_unlock= sflash_write_protect_unlock,
	.chiperase           = sflash_chiperase,
	.erasedata           = sflash_erasedata,
	.pageprogram         = sflash_pageprogram,
	.test                = NULL,
	.calcblockrange      = sflash_calcblockrange,
	.badinfo             = NULL,
	.pageprogram_yaffs2  = NULL,
	.readoob             = NULL,
	.writeoob            = NULL
#endif
};

