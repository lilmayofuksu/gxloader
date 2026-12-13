/*****************************************
  Copyright (c) 2003-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#ifndef __BOOTLOADER_NANDFLASH_H
#define __BOOTLOADER_NANDFLASH_H

#include "mtd.h"
#include "nand.h"

#include "gxhwlib_registers.h"

// constant definitions
#define CONFIG_SYS_MAX_NAND_DEVICE               1
#define CONFIG_SYS_NAND_MAX_CHIPS                1
#define CONFIG_SYS_NAND_BASE                     REG_BASE_NANDFLASH


#if 0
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

#endif
//////////////////////////////////////from nand.h in include//////////////////////////////////

extern int board_nand_init(struct nand_chip *nand);

typedef struct mtd_info nand_info_t;

extern int nand_curr_device;
extern nand_info_t nand_info[];

static inline int nand_read(nand_info_t *info, loff_t ofs, size_t *len, u_char *buf)
{
	return info->read(info, ofs, *len, (size_t *)len, buf);
}

static inline int nand_write(nand_info_t *info, loff_t ofs, size_t *len, u_char *buf)
{
	return info->write(info, ofs, *len, (size_t *)len, buf);
}

static inline int nand_block_isbad(nand_info_t *info, loff_t ofs)
{
	return info->block_isbad(info, ofs);
}

static inline int nand_erase(nand_info_t *info, loff_t off, size_t size)
{
	struct erase_info instr;

	instr.mtd = info;
	instr.addr = off;
	instr.len = size;
	instr.callback = 0;

	return info->erase(info, &instr);
}

/*****************************************************************************
 * declarations from nand_util.c
 ****************************************************************************/

struct nand_write_options {
	u_char *buffer;		/* memory block containing image to write */
	ulong length;		/* number of bytes to write */
	ulong offset;		/* start address in NAND */
	int quiet;		/* don't display progress messages */
	int autoplace;		/* if true use auto oob layout */
	int forcejffs2;		/* force jffs2 oob layout */
	int forceyaffs;		/* force yaffs oob layout */
	int noecc;		/* write without ecc */
	int writeoob;		/* image contains oob data */
	int pad;		/* pad to page size */
	int blockalign;		/* 1|2|4 set multiple of eraseblocks
				 * to align to */
};

typedef struct nand_write_options nand_write_options_t;
typedef struct mtd_oob_ops mtd_oob_ops_t;

struct nand_read_options {
	u_char *buffer;		/* memory block in which read image is written*/
	ulong length;		/* number of bytes to read */
	ulong offset;		/* start address in NAND */
	int quiet;		/* don't display progress messages */
	int readoob;		/* put oob data in image */
};

typedef struct nand_read_options nand_read_options_t;

struct nand_erase_options {
	ulong length;		/* number of bytes to erase */
	ulong offset;		/* first address in NAND to erase */
	int quiet;		/* don't display progress messages */
	int jffs2;		/* if true: format for jffs2 usage
				 * (write appropriate cleanmarker blocks) */
	int scrub;		/* if true, really clean NAND by erasing
				 * bad blocks (UNSAFE) */
};

typedef struct nand_erase_options nand_erase_options_t;

int nand_read_skip_bad(nand_info_t *nand, loff_t offset, size_t *length,
		u_char *buffer);
int nand_write_skip_bad(nand_info_t *nand, loff_t offset, size_t *length,
		u_char *buffer);
int nand_erase_opts(nand_info_t *meminfo, const nand_erase_options_t *opts);

#define NAND_LOCK_STATUS_TIGHT	0x01
#define NAND_LOCK_STATUS_LOCK	0x02
#define NAND_LOCK_STATUS_UNLOCK 0x04

int nand_lock( nand_info_t *meminfo, int tight );
int nand_unlock( nand_info_t *meminfo, ulong start, ulong length );
int nand_get_lock_status(nand_info_t *meminfo, loff_t offset);

#ifdef CONFIG_SYS_NAND_SELECT_DEVICE
//void board_nand_select_device(struct nand_chip *nand, int chip);
#endif

__attribute__((noreturn)) void nand_boot(void);

#endif
