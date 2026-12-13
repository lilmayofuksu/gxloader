/*
 * (C) Copyright 2005
 * 2N Telekomunikace, a.s. <www.2n.cz>
 * Ladislav Michl <michl@2n.cz>
 *
 * See file CREDITS for list of people who contributed to this
 * project.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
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

#include "types.h"
#include "flash.h"
#include "nand.h"
//#include "gx3xxx_nand.h"
#include "gx3201_nand.h"
#include "rtc.h"

#ifndef CONFIG_SYS_NAND_BASE_LIST
#define CONFIG_SYS_NAND_BASE_LIST { CONFIG_SYS_NAND_BASE }
#endif


int nand_curr_device = -1;
nand_info_t nand_info[CONFIG_SYS_MAX_NAND_DEVICE];

static struct nand_chip nand_chip[CONFIG_SYS_MAX_NAND_DEVICE] = {{0}};
static ulong base_address[CONFIG_SYS_MAX_NAND_DEVICE] = CONFIG_SYS_NAND_BASE_LIST;

static const char default_nand_name[] = "nand";
static __attribute__((unused)) char dev_name[CONFIG_SYS_MAX_NAND_DEVICE][8];

static void nand_init_chip(struct mtd_info *mtd, struct nand_chip *nand,
		ulong base_addr)
{
	int maxchips = CONFIG_SYS_NAND_MAX_CHIPS;
	int __attribute__((unused)) i = 0;

	if (maxchips < 1){

		maxchips = 1;
	}

	mtd->priv = nand;

	nand->IO_ADDR_R = nand->IO_ADDR_W = (void  __iomem *)base_addr;

	if (board_nand_init(nand) == 0){

		if (nand_scan(mtd, maxchips) == 0){

			if (!mtd->name){

				mtd->name = (char *)default_nand_name;
			}
			else{

				mtd->name = (char *)default_nand_name;
			}

		}
		else
			mtd->name = NULL;
	} 
	else{

		mtd->name = NULL;
		mtd->size = 0;
	}

}

static int nandflash_init(int verbose)
{
	int i;
	uint32_t size = 0;

	for (i = 0; i < CONFIG_SYS_MAX_NAND_DEVICE; i++) 
	{
		nand_init_chip(&nand_info[i], &nand_chip[i], base_address[i]);
		size += nand_info[i].size / 1024;

		if (nand_curr_device == -1)
			nand_curr_device = i;
	}

	//printf("Flash size\t: %uMB\r\n\r\n", size/1024);

#ifdef CONFIG_SYS_NAND_SELECT_DEVICE
	/*
	 * Select the chip in the board/cpu specific driver
	 */
	//board_nand_select_device(nand_info[nand_curr_device].priv, nand_curr_device);
#endif
	if (nand_curr_device == -1)
		return -1;
	else 
		return 0;
}

#ifdef CONFIG_ENABLE_FULLFUNCTION
static void nand_erase_remap(loff_t *offset, loff_t *length)
{
	uint32_t block_size = GX3201_NAND_2K_PAGESIZE * 64;
	int addr = *offset;
	int len = *length;
	*offset = addr / block_size * block_size;
	*length = (addr + len - 1) / block_size * block_size;
	if((addr + len - 1) % block_size){
		printf("length=0x%x\n", *length);
		*length += block_size;
		printf("length=0x%x\n", *length);
	}
}

static void nandflash_chiperase(void)
{
	int ret = 0;
	int quiet = 1;
	int clean = 0;
	nand_erase_options_t opts;
	nand_info_t *nand = &nand_info[nand_curr_device];
	memset(&opts, 0, sizeof(opts));
	opts.offset = 0;
	opts.length = nand->size;
	opts.jffs2  = clean;
	opts.quiet  = quiet;

	ret = nand_erase_opts(nand, &opts);
	printf("%s\n", ret ? "ERROR" : "OK");
}

static void nandflash_blockerase(uint32_t addr, uint32_t len)
{
	int ret = 0;
	int quiet = 0;
	int clean = 0;
	nand_erase_options_t opts;
	nand_info_t *nand = &nand_info[nand_curr_device];

	memset(&opts, 0, sizeof(opts));
	opts.offset = addr;
	opts.length = len;
	opts.jffs2  = clean;
	opts.quiet  = quiet;

	printf("offset=0x%x,lenght=0x%x\n", opts.offset, opts.length);

	nand_erase_remap(&opts.offset, &opts.length);

	printf("offset=0x%x,lenght=0x%x\n", opts.offset, opts.length);
	ret = nand_erase_opts(nand, &opts);
	printf("erase ret=%d\n", ret);
	//ret = nand_erase(nand, addr, len);   //nand_erase(nand_info_t *info, loff_t off, size_t size)
	printf("%s\n", ret ? "ERROR" : "OK");
}

static int nandflash_pageprogram(uint32_t addr, uint8_t *data, uint32_t len)
{
	int ret;
	uint32_t temp, page_num;
	nand_info_t *nand = &nand_info[nand_curr_device];

	page_num = len / nand->writesize;
	temp = len % nand->writesize;
	if (temp)
		len = (page_num + 1) * nand->writesize;

	//ret = nand_write_skip_bad(nand, addr, &len, (uint8_t *)data);
	ret = nand_write_skip_bad(nand, addr, &len, (uint8_t *)data, 0);
	//ret = nand_write(nand, addr, &len, (uint8_t *)data);

	return ret;
}

static void nandflash_calcblockrange(uint32_t addr, uint32_t len, uint32_t *pstart, uint32_t *pend)
{
	uint32_t block, start_addr = addr;
	nand_info_t *nand = &nand_info[nand_curr_device];

	block = start_addr / nand->erasesize;
	*pstart = block * nand->erasesize;

	start_addr += len;
	block = start_addr / nand->erasesize;
	if (start_addr % nand->erasesize == 0) 
	{
		*pend = block * nand->erasesize;
	} 
	else 
	{
		*pend = (block + 1) * nand->erasesize;
	}
}

static int nandflash_badinfo(void)
{
	unsigned long off;
	nand_info_t *nand = NULL;

	nand = &nand_info[nand_curr_device];

	printf("\nfind bad blocks start \n");

	for (off = 0; off < nand->size; off += nand->erasesize) {
		if (nand_block_isbad(nand, off)) 
			printf("\nDevice %d bad blocks:  %08lx\n", nand_curr_device, off);
	}
	printf("\nfind bad blocks end\n");

	return 0;
}


static int nandflash_pageprogram_yaffs2(uint32_t addr, uint8_t *data, uint32_t len)
{
#if defined(CONFIG_ENABLE_ROOTFS_YAFFS2)       //add yaffs2 file system support
	int ret;
	nand_info_t *nand = &nand_info[nand_curr_device];

	nand->rw_oob = 1;
	nand->skipfirstblk = 1;
	ret = nand_write_skip_bad(nand, addr, &len, (uint8_t *)data);
	nand->skipfirstblk = 0;
	nand->rw_oob = 0;

	return ret;
#else
	return 0;
#endif
}

static int nandflash_readoob(uint32_t addr, uint8_t *data, uint32_t len)
{
	int ret;
	nand_info_t *nand = &nand_info[nand_curr_device];
	/* out-of-band data */
	mtd_oob_ops_t ops = 
	{
		.oobbuf = (u8 *)data,
		.ooblen = len,
		.mode = MTD_OOB_RAW
	};

	ret = nand->read_oob(nand, addr, &ops);

	return ret;
}

static int nandflash_writeoob(uint32_t addr, uint8_t *data, uint32_t len)
{
	int ret;
	nand_info_t *nand = &nand_info[nand_curr_device];
	mtd_oob_ops_t ops = {
		.oobbuf = (u8 *)data,
		.ooblen = len,
		.mode = MTD_OOB_RAW
	};

	ret = nand->write_oob(nand, addr, &ops);

	return ret;
}

#endif

struct nandflash_remap_s{
	uint32_t saddr;
	uint32_t sread_off;
	uint32_t slen;
	uint32_t eaddr;
	uint32_t eread_off;
	uint32_t elen;
	uint32_t mainaddr;
	uint32_t mainlen;
};

/* add by huangjb to support not aligned addr & bytes read*/
static void nand_read_remap(uint32_t addr, uint32_t len, struct nandflash_remap_s *remap, uint32_t uintsize)
{
	uint32_t page_s,page_e;
	page_s = addr / uintsize;
	page_e = (addr + len) / uintsize;
	if((page_e - page_s) == 0){			// 1page
		remap->sread_off 	= addr % uintsize;
		remap->saddr 		= addr - remap->sread_off;
		remap->slen 	 	= len;
		remap->elen			= 0;
		remap->mainlen		= 0;
	}else if((page_e - page_s) == 1){	// 2pages
		remap->sread_off 	= addr % uintsize;
		remap->saddr 		= addr - remap->sread_off;
		remap->slen 	 	= uintsize - remap->sread_off;
		remap->eread_off 	= 0;
		remap->elen 		= (addr + len) % uintsize;
		remap->eaddr 		= (addr + len) - remap->elen;
		remap->mainlen		= 0;	
	}else { 							// >=3pages
		remap->sread_off 	= addr % uintsize;
		remap->saddr 		= addr - remap->sread_off;
		if(remap->sread_off){
			remap->slen 	 	= uintsize - remap->sread_off;
		}else{
			remap->slen 	= 0;
		}
		remap->eread_off 	= 0;
		remap->elen 		= (addr + len) % uintsize;
		remap->eaddr 		= (addr + len) - remap->elen;
		if(remap->slen){
			remap->mainaddr 	= remap->saddr + uintsize;
		}else{
			remap->mainaddr 	= remap->saddr;
		}
		remap->mainlen		= len - remap->slen - remap->elen;			
	}
}

static int nandflash_readdata(uint32_t addr, uint8_t *data, uint32_t len)
{
	int ret = 0;
	nand_info_t *nand = &nand_info[nand_curr_device];
	uint8_t *p_data = data, *p_malloc =NULL;
	struct nandflash_remap_s remap;
	uint32_t page_size = GX3201_NAND_2K_PAGESIZE;
	
	p_malloc = malloc(GX3201_NAND_2K_PAGESIZE);
	nand_read_remap(addr, len, &remap, GX3201_NAND_2K_PAGESIZE);
	if(remap.slen > 0)
	{
		ret = nand_read_skip_bad(nand, remap.saddr, &page_size, p_malloc);
		if(ret != 0)
			goto out;
		memcpy(p_data, (p_malloc+remap.sread_off), remap.slen);
	}
	if(remap.elen > 0)
	{
		ret = nand_read_skip_bad(nand, remap.eaddr, &page_size, p_malloc);
		if(ret != 0)
			goto out;
		memcpy((p_data+len-remap.elen), (p_malloc+remap.eread_off), remap.elen);
	}
	if(remap.mainlen > 0)
	{
		ret = nand_read_skip_bad(nand, remap.mainaddr, &remap.mainlen, (data+remap.slen));
		if(ret != 0)
			goto out;
	}
	/*
	ret = nand_read_skip_bad(nand, addr, &len, data);
	//ret = nand_read(nand, addr, &len, data);
	*/
out:
	if(p_malloc != NULL)
	{
		free(p_malloc);
	}
	return ret;
}
static uint32_t nandflash_getsize(void)
{
	int i ;
	uint32_t size = 0;

	for (i = 0; i <= nand_curr_device; i++) 
	{
		size += nand_info[i].size;
	}

	return size;
}

struct flash_op gxflash_nand_ops = 
{
	.init                = nandflash_init,
	.readdata            = nandflash_readdata,
	.getsize             = nandflash_getsize,
	.write_protect_mode  = NULL,
	.write_protect_status= NULL,
	.write_protect_lock  = NULL,
	.write_protect_unlock= NULL,

#ifdef CONFIG_ENABLE_FULLFUNCTION
	.chiperase           = nandflash_chiperase,
	.erasedata           = nandflash_blockerase,
	.pageprogram         = nandflash_pageprogram,
	.test                = NULL,
	.calcblockrange      = nandflash_calcblockrange,
	.badinfo             = nandflash_badinfo,
	.pageprogram_yaffs2  = nandflash_pageprogram_yaffs2,
	.readoob             = nandflash_readoob,
	.writeoob            = nandflash_writeoob
#endif

};
