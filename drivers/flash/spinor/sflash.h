/*****************************************
  Copyright (c) 2003-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#ifndef __BOOTLOADER_SFLASH_H
#define __BOOTLOADER_SFLASH_H
#include "spi.h"

#ifndef NULL
#define NULL 0
#endif

// GX series serial flash
#define GX_CMD_WREN           0x06	// write enable
#define GX_CMD_WRDI           0x04	// write disable
#define GX_CMD_RDSR1          0x05	// read status1 register
#define GX_CMD_WRSR           0x01	// write status/configure register
#define GX_CMD_RDSR2          0x35	// read status2/configure register
#define GX_CMD_READ           0x03	// read data bytes
#define GX_CMD_FAST_READ      0x0b	// read data bytes at higher speed
#define GX_CMD_DREAD          0x3B	// read data dual output
#define GX_CMD_QREAD          0x6B	// read data quad output
#define GX_CMD_PP             0x02	// page program
#define GX_CMD_SE             0x20	// sector erase
#define GX_CMD_BE             0xd8	// block erase
#define GX_CMD_CE             0xc7	// chip erase
#define GX_CMD_DP             0xb9	// deep power down
#define GX_CMD_RES            0xab	// release from deep power down
#define GX_CMD_READID         0x9F      // read ID
#define GX_CMD_READID_BAK     0x90      // read ID for WinBond

// GX25Lxx series status regsiter
#define GX_STAT_WIP           0x01	// write in progress bit
#define GX_STAT_WEL           0x02	// write enable latch
#define GX_STAT_BP0           0x04	// block protect bit 0
#define GX_STAT_BP1           0x08	// block protect bit 1
#define GX_STAT_BP2           0x10	// block protect bit 2
#define GX_STAT_SRWD          0x80	// status register write protect

// page size of pageprogram command
#define GX_PAGESIZE            256	// GX25L : 256 bytes

/*
 * spi write protect mode Macro
 */
#define WP_BOTTOM             0x1
#define WP_TOP                0x2
#define WP_UNIFORM            0x4

/*
 * spi otp function
 */
#define OTP                   0x8

/*
 * spi read/write/erase  mode Macro
 */
#define FAST_READ	      0X10
#define DUAL_READ	      0X20
#define QUAD_READ	      0X40

#define FAST_PP  	      0X100
#define DUAL_PP               0X200
#define QUAD_PP	              0X400

#define FAST_ERASE  	      0X1000
#define DUAL_ERASE            0X2000
#define QUAD_ERASE	      0X4000

enum {
	STATUS_LOCK,
	STATUS_UNLOCK,
};

//
// Serial Flash interfaces between different models
//

enum { 
	SFLASH_VENDOR_GX = -1,
	/*  
	 *En25qXX spi Flash, Eon Silicon Solution Inc. www.eonssi.com
	 *bp3: 0 bottom mode  1 top mode different from others
	 */

	// Support for En25f16-100HIP 16 MBit devices.
	En25f16   = 0x0,

	// Support for En25q16 16 MBit devices.
	En25q16   = 0x1,

	// Support for En25qh16-104HIP 16 MBit devices.
	En25qh16  = 0x2,

	// Support for En25q32 32 MBit devices.
	En25f32   = 0x3,

	// Support for En25q32 32 MBit devices.
	En25q32   = 0x4,

	// Support for En25q64 64 MBit devices.
	En25q64   = 0x5,

	// Support for En25q128 64 MBit devices.
	En25q128  = 0x6,

	/*  
	 *F25lXX spi Flash, Elite Semiconductor Memory Technology Inc. 
	 *0 top 1 bottom for ESMI Spi Flash
	 */

	// Support for F25L016PA 16 MBit devices.
	F25L016   = 0x20,

	// Support for F25L032QA 32 MBit devices.
	F25L032   = 0x21,

	/*  
	 *GD25XX spi Flash, Elite Semiconductor Memory Technology Inc 
	 */

	// Support for GD25Q16 16 MBit devices.
	GD25Q16   = 0x30,

	// Support for GD25Q32 32 MBit devices.
	GD25Q32   = 0x31,

	// Support for GD25Q64 64 MBit devices.
	GD25Q64   = 0x32,

	// Support for GD25Q128 128 MBit devices.
	GD25Q128   = 0x33,

	/*  
	 *M25PXX spi Flash, Micron(Numonyx) 
	 */
	// Support for FLASH M25P016 16MBit devices.
	M25P016   = 0x40,

	// Support for FLASH N25Q032 32MBit devices.
	N25Q032   = 0x41,

	// Support for FLASH N25Q064 64MBit devices.
	N25Q064   = 0x42,

	// Support for FLASH M25P128 128MBit devices.
	M25P128   = 0x43,

	// Support for FLASH N25Q128 128MBit devices.
	N25Q128   = 0x44,

	/*     
	 *MX25LXX spi Flash    
	 */
	Mx25L16   = 0x60 ,

	// Support for Mx25L3235D 32 MBit devices.
	Mx25L32   = 0x61,

	// Support for Mx25L6445E 64 MBit devices.
	Mx25L64   = 0x62,

	// Support for Mx25L12835E 128 MBit devices.
	Mx25L128  = 0x63,

	/*
	 *W25QXX spi Flash, Winbond   
	 *default CMP = 0, which is default value for Winbond Spi Flash   
	 */ 

	// Support for W25Q16BV /W25Q16 16 MBit devices.
	W25Q16    = 0x80,

	// Support for W25Q32BV /W25Q32 32 MBit devices.
	W25Q32    = 0x81,

	// Support for W25Q32DW 32 MBit devices.
	W25Q32DW  = 0x82,

	// Support for W25Q64BV /W25Q64 64 MBit devices.
	W25Q64    = 0x83,

	// Support for W25Q128BV /W25Q128 128 MBit devices.
	W25Q128   = 0x84,


	/*     
	 *S25FLXX spi Flash, Spansion    
	 *for some reasons, not support write protect   
	 */ 

	//// Support for S25FL016k 16 MBit devices.
	//S25FL016 = 0xa0,
	// Support for S25FL032P 32 MBit devices.
	S25FL032 = 0xa1,
	// Support for S25FL064P 64 MBit devices.
	S25FL064 = 0xa2,

	// Support for S25FL128P 128 MBit devices.
	S25FL128 = 0xa3,
};

struct wp_range {
	unsigned int start;     /*  starting address */
	unsigned int len;       /*  len */
};

struct gxspi_range {
	unsigned short int sec : 1;      /*  if 1, bp[2:0] describe sectors */
	unsigned short int tb  : 1;      /*  top/bottom select, 0 bottom  1 top,*/ 
	unsigned short int bp  : 3;      /*  bp2 bp1 bp0 block protect bitfield */
	struct wp_range    range;
};

typedef struct {
	int  model;
	unsigned int       sectorsize;   // size of  sector.
	unsigned int       nsector;  // Number of sectors on device.  int size;    
	int                deviceid;
	unsigned int       size;   // Number of pages in a sector.
	struct gxspi_range *prange;//pointer to spi_writeprotect_addrrange
	unsigned int       count;        //sizeof(table)/sizeof(struct gxspi_range) 
	unsigned int       param;
} sflash_db_t;

typedef struct sflash_op_struct {
	int vendor;
	sflash_db_t *sflash_list;

	int  (*detect)      (struct sflash_op_struct ** pop, sflash_db_t ** pdb, int verbose);
	int  (*readstatus)  (void);
	void (*writeenable) (void);
	void (*writedisable)(void);
	void (*chiperase)   (sflash_db_t * pdb);
	void (*sectorerase) (sflash_db_t * pdb, unsigned int addr);
	void (*pageprogram) (sflash_db_t * pdb, unsigned int addr, unsigned char *data, unsigned int len);
	int  (*readl) (sflash_db_t * pdb, unsigned int addr, unsigned char *to, unsigned int len);
} sflash_op_t;

struct spi_flash_info
{
	int  index;
	sflash_op_t *pop;
	sflash_db_t *pdb;
}; 

void sflash_commandops(unsigned int cmd);
int sflash_readstatus1(void);
int sflash_readstatus2(void);
int sflash_writestatus(unsigned char* wbuf, unsigned int wbuf_len);
unsigned char inline sflash_readb(void);
void inline sflash_writeb(unsigned int data);
unsigned short inline sflash_readw(void);
void inline sflash_writew(unsigned int data);
unsigned int inline sflash_readl(void);
void inline sflash_writel(unsigned int data);
void sflash_write_protect_lock_spansion_pre(void);

#endif
