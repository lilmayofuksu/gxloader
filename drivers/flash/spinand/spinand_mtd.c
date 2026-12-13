/*
spinand_mtd.c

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

static int spinand_read_ops(loff_t from,
			  struct mtd_oob_ops *ops)
{
	struct spinand_info *info = &g_spinand_info;
	int page_id, page_offset, page_num, oob_num;

	int count;
	int main_ok, main_left, main_offset;
	int oob_ok, oob_left;
	
	signed int retval;
	signed int errcode=0;

	if (!info->buf)
		return -1;

	page_id = from >> info->page_shift;

	/* for main data */
	page_offset = from & info->page_mask;
	page_num = (page_offset + ops->len + info->page_main_size -1 ) / info->page_main_size;

	/* for oob */
	oob_num = (ops->ooblen + info->ecclayout->oobavail -1) / info->ecclayout->oobavail;

	count = 0;

	main_left = ops->len;
	main_ok = 0;
	main_offset = page_offset;

	oob_left = ops->ooblen;
	oob_ok = 0;

	/*printk("func(%s) line(%d):page_id=%d,page_offset=%d,page_num=%d,main_left=%d,ops->len=%d\n", \
			__func__, __LINE__, page_id, page_offset, page_num, main_left, ops->len);*/

	while (1)
	{
		if (count < page_num || count < oob_num) 
		{
			memset(info->buf, 0, info->page_size); 
			retval = info->read_page(page_id + count, 0, info->page_size, info->buf);
			if (retval != 0)
			{
				errcode = -1;
				printf("spinand_read_ops: fail, page=%d!\n", page_id);

				return errcode;
			}
		}
		else
		{
			break;
		}
	
		if (count < page_num && ops->datbuf) 
		{
			int size;

			if ((main_offset + main_left) < info->page_main_size)
			{
				size = main_left;
			}
			else
			{
				size = info->page_main_size - main_offset;
			}
			
			//memcpy (ops->datbuf + main_ok, info->buf, size);
			memcpy (ops->datbuf + main_ok, info->buf + main_offset, size);

			main_ok += size;
			main_left -= size;
			main_offset = 0;

			ops->retlen = main_ok;
		}

		if (count < oob_num && ops->oobbuf && info->oobbuf)
		{
			int size;
			int offset, len, temp;
		
			/* repack spare to oob */
			memset(info->oobbuf, 0, info->ecclayout->oobavail);

			temp = 0;
			offset = info->ecclayout->oobfree[0].offset;
			len = info->ecclayout->oobfree[0].length;
			memcpy (info->oobbuf + temp, info->buf + info->page_main_size + offset, len);
	
			temp += len;
			offset = info->ecclayout->oobfree[1].offset;
			len = info->ecclayout->oobfree[1].length;
			memcpy (info->oobbuf + temp, info->buf + info->page_main_size + offset, len);
	
			temp += len;
			offset = info->ecclayout->oobfree[2].offset;
			len = info->ecclayout->oobfree[2].length;
			memcpy (info->oobbuf + temp, info->buf + info->page_main_size + offset, len);

			temp += len;
			offset = info->ecclayout->oobfree[3].offset;
			len = info->ecclayout->oobfree[3].length;
			memcpy (info->oobbuf + temp, info->buf + info->page_main_size + offset, len);

			/* copy oobbuf to ops oobbuf */
			if (oob_left < info->ecclayout->oobavail) 
			{
				size = oob_left;
			}
			else
			{
				size = info->ecclayout->oobavail;
			}

			memcpy (ops->oobbuf + oob_ok, info->oobbuf, size);

			oob_ok += size;
			oob_left -= size;

			ops->oobretlen = oob_ok;
		}

		count++;
	}
	return errcode;
}

static int spinand_write_ops(loff_t to,
			  struct mtd_oob_ops *ops)
{
	struct spinand_info *info = &g_spinand_info;
	int page_id, page_offset, page_num, oob_num;

	int count;

	int main_ok, main_left, main_offset;
	int oob_ok, oob_left;
	
	signed int retval;
	signed int errcode=0;

	if (!info->buf)
		return -1;

	page_id = to >> info->page_shift;

	/* for main data */
	page_offset = to & info->page_mask;
	page_num = (page_offset + ops->len + info->page_main_size -1 ) / info->page_main_size;

	/* for oob */
	oob_num = (ops->ooblen + info->ecclayout->oobavail -1) / info->ecclayout->oobavail;

	count = 0;

	main_left = ops->len;
	main_ok = 0;
	main_offset = page_offset;

	oob_left = ops->ooblen;
	oob_ok = 0;

	/*printk("func(%s) line(%d):page_id=%d,page_offset=%d,page_num=%d,main_left=%d,ops->len=%d\n", \
			__func__, __LINE__, page_id, page_offset, page_num, main_left, ops->len);*/

	while (1)
	{
		if (count < page_num || count < oob_num) 
		{
			memset(info->buf, 0xFF, info->page_size); 
		}
		else
		{
			break; 
		}

		if (count < page_num && ops->datbuf) 
		{
			int size;

			if ((main_offset + main_left) < info->page_main_size)
			{
				size = main_left;
			}
			else
			{
				size = info->page_main_size - main_offset;
			}

			memcpy (info->buf, ops->datbuf + main_ok, size);
			
			main_ok += size;
			main_left -= size;
			main_offset = 0;

		}

		if (count < oob_num && ops->oobbuf && info->oobbuf)
		{
			int size;
			int offset, len, temp;

			memset(info->oobbuf, 0xFF, info->ecclayout->oobavail);

			if (oob_left < info->ecclayout->oobavail) 
			{
				size = oob_left;
			}
			else
			{
				size = info->ecclayout->oobavail;
			}

			memcpy (info->oobbuf, ops->oobbuf + oob_ok, size);

			oob_ok += size;
			oob_left -= size;

			/* repack oob to spare */
			temp = 0;
			offset = info->ecclayout->oobfree[0].offset;
			len = info->ecclayout->oobfree[0].length;
			memcpy (info->buf + info->page_main_size + offset, info->oobbuf + temp, len);
		
			temp += len;
			offset = info->ecclayout->oobfree[1].offset;
			len = info->ecclayout->oobfree[1].length;
			memcpy (info->buf + info->page_main_size + offset, info->oobbuf + temp, len);

			temp += len;
			offset = info->ecclayout->oobfree[2].offset;
			len = info->ecclayout->oobfree[2].length;
			memcpy (info->buf + info->page_main_size + offset, info->oobbuf + temp, len);

			temp += len;
			offset = info->ecclayout->oobfree[3].offset;
			len = info->ecclayout->oobfree[3].length;
			memcpy (info->buf + info->page_main_size + offset, info->oobbuf + temp, len);
		
		}

		if (count < page_num || count < oob_num) 
		{

			retval = info->program_page(page_id + count, 0, info->page_size, info->buf);
			//retval = info->program_page(spi_nand, info, page_id + count, 0, info->page_main_size, info->buf);
			if (retval != 0)
			{
				errcode = -1;
				printf("spinand_write_ops: fail, page=%d!\n", page_id);

				return errcode;
			}
		}

		if (count < page_num && ops->datbuf) 
		{
			ops->retlen = main_ok;
		}

		if (count < oob_num && ops->oobbuf && info->oobbuf)
		{
			ops->oobretlen = oob_ok;
		}

		count++;

	}

	return errcode;
}

static int spinand_read(loff_t from, size_t len,
	size_t *retlen, u_char *buf)
{
	struct mtd_oob_ops ops = {0};
	int ret;
	
	/* Do not allow reads past end of device */
	if ((from + len) > g_spinand_info.nand_size){
		printf("error: read addr+len > spi nand size.");
		return -1;
	}

	if (!len)
		return 0;

	ops.len = len;
	ops.datbuf = buf;

	ret = spinand_read_ops(from, &ops);
 
 	*retlen = ops.retlen;

	return ret;
}

static int spinand_write(loff_t to, size_t len,
	size_t *retlen, const u_char *buf)
{
	struct mtd_oob_ops ops = {0};
	int ret;
	
	/* Do not allow reads past end of device */
	if ((to + len) > g_spinand_info.nand_size){
		printf("error: write addr+len > spi nand size.");
		return -1;
	}
	if (!len)
		return 0;

	ops.len = len;
	ops.datbuf = (uint8_t *)buf;

	ret =  spinand_write_ops(to, &ops);

	*retlen = ops.retlen;

	return ret;
}

static int spinand_read_oob(loff_t from,
			  struct mtd_oob_ops *ops)
{
	int ret;

	ret = spinand_read_ops(from, ops);

	return ret;
}

static int spinand_write_oob(loff_t to,
			  struct mtd_oob_ops *ops)
{
	int ret;

	ret = spinand_write_ops(to, ops);

	return ret;
}

/**
 * spinand_erase - [MTD Interface] erase block(s)
 * @param mtd		MTD device structure
 * @param instr		erase instruction
 *
 * Erase one ore more blocks
 */
static int spinand_erase(struct erase_info *instr)
{
	struct spinand_info *info = &g_spinand_info;
	u16 block_id, block_num, count;
	signed int retval=0;
	signed int errcode=0;

	//printk("%s\n", __func__);

	/*printf("spinand_erase: start = 0x%012llx, len = %llu\n",
	      (unsigned long long)instr->addr, (unsigned long long)instr->len);*/

	/* check address align on block boundary */
	if (instr->addr & (info->block_main_size - 1)) {
		printf("spinand_erase: Unaligned address\n");
		return -1;
	}

	if (instr->len & (info->block_main_size - 1)) {
		printf("spinand_erase: "
		      "Length not block aligned\n");
		return -1;
	}

	/* Do not allow erase past end of device */
	if ((instr->len + instr->addr) > info->usable_size) {
		printf("spinand_erase: "
		      "Erase past end of device\n");
		return -1;
	}

	instr->fail_addr = 0xffffffff;	//MTD_FAIL_ADDR_UNKNOWN;

	block_id = instr->addr >> info->block_shift;
	block_num = instr->len >> info->block_shift; 
	count = 0;
	
	while (count < block_num )
	{
		retval = info->erase_block(block_id+count);

		if (retval!=0)
		{
			retval = info->erase_block(block_id+count);
			if (retval!=0)
			{
				printf("spinand_erase: fail, block=%d!\n", block_id+count);
				errcode = -1;
			}
		}
		count++;
	}
	
	if (errcode == 0)
	{
		instr->state = MTD_ERASE_DONE;
	}

	/* Do call back function */
	if(instr->callback)
		instr->callback(instr);
	
	return errcode;
}

static int spinand_block_isbad(loff_t ofs)
{
	struct spinand_info *info = &g_spinand_info;
	u16 block_id;
	u8 is_bad = 0x00;
	u8 ret = 0;

	//printk("%s\n", __func__);

	block_id = ofs >> info->block_shift;

	info->read_page(block_id*info->page_num_per_block, info->page_main_size, 1, &is_bad);

	if (is_bad != 0xFF)
	{
		ret =  1;	
		//printk("%s:block is bad.\n", __func__);
	} else {
		//printk("%s:block is ok.\n", __func__);
	}

	return ret; 
}

/**
 * spinand_block_markbad - [MTD Interface] Mark bad block
 * @param mtd		MTD device structure
 * @param ofs       Bad block number
 */
static int spinand_block_markbad(loff_t ofs)
{
	struct spinand_info *info = &g_spinand_info;
	u16 block_id;
	u8 is_bad = 0x00; 
	u8 ret = 0;
	

	block_id = ofs >> info->block_shift;

	//printk("%s:block_id = %d\n", __func__, block_id);

	info->program_page(block_id*info->page_num_per_block, info->page_main_size, 1, &is_bad);

	return ret;
}

static int spinand_readdata(unsigned int addr, unsigned char *data, unsigned int len)
{
	size_t retlen = -1;
	spinand_read(addr, len, &retlen, data);
	return retlen;
}

static int spinand_writedata(unsigned int addr, unsigned char *data, unsigned int len)
{
	size_t retlen = -1;
	spinand_write(addr, len, &retlen, data);
	return retlen;
}

static void nand_erase_remap(uint32_t *offset, uint32_t *length)
{
	uint32_t block_size = 2048 * 64;
	int addr = *offset;
	int len = *length;
	*offset = addr / block_size * block_size;
	*length = (addr + len - 1) / block_size * block_size;
	if((addr + len - 1) % block_size){
		*length += block_size;
	}
}

static void spinand_erasedata(unsigned int addr, unsigned int len)
{
	struct erase_info e_info = {0};
	e_info.addr = addr;
	e_info.len = len;
	nand_erase_remap(&e_info.addr, &e_info.len);
	printf("spinand erase offset=0x%x, length=0x%x\n", e_info.addr, e_info.len);
	spinand_erase(&e_info);
}

static unsigned int spinand_getsize(void)
{
	return g_spinand_info.nand_size;
}

struct flash_op gxflash_spinand_ops =
{
	.init                = spinand_init,
	.readdata            = spinand_readdata,
	.getsize             = spinand_getsize,
	.write_protect_mode  = NULL,
	.write_protect_status= NULL,
	.write_protect_lock  = NULL,
	.write_protect_unlock= NULL,
	.chiperase           = NULL,
	.erasedata           = spinand_erasedata,
	.pageprogram         = spinand_writedata,
	.calcblockrange      = NULL,
	.badinfo             = NULL,
	.pageprogram_yaffs2  = NULL,
	.readoob             = NULL,
	.writeoob            = NULL
};

