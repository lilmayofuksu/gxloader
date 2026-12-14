#ifndef __COPY_CFG_H__
#define __COPY_CFG_H__

//配置操作次数或大小
//===========================================================
#define BOOTLOADER_COPY_SIZE	0x24000

#define DOWNLOAD_SIZE 		2048
#define WAIT_TIMES 		10000


#define SR_RDRF                (0x1 << 5)
//#define SR_TDRE              (0x1 << 7)


//配置基址
//===========================================================
#define UART_BASE 		0x00400000
#define P_FLASH_BASE 		0x10000000
#define NAND_FLASH_BASE         0xa0600000
//===========================================================


//配置操作命令
//===========================================================
#define SPI_FLASH_READ_CMD 	 0x3
#define NAND_FLASH_RESET_CMD     0xff
#define NAND_FLASH_READ_CMD1     0x0
#define NAND_FLASH_READ_CMD2     0x30
//===========================================================

//定义三种NAND FLASH类型
//===========================================================
#define NAND_TYPE_3_CYCLE        0x3
#define NAND_TYPE_4_CYCLE_512    0x4
#define NAND_TYPE_4_CYCLE_2K     0x6
#define NAND_TYPE_5_CYCLE        0x5
//===========================================================

//SPI FlASH 寄存器定义相关部分
//===========================================================
struct spi {
	uint32_t spicr;
	uint32_t spisr;
	uint32_t spitx;
	uint32_t spirx;
};

#define SPICSPOL        	(0x1 << 10)
#define SPIGO           	(0x1 << 12)
#define SPISR_RX_READY  	(0x1 << 0)
#define	SPICSFORCE		(0x1 << 16)
#define	SPICSEN			(0x1 << 17)
//===========================================================


//NAND FLASH 寄存器定义相关部分
//===========================================================
struct nand {
	volatile u32  cfg_module;
	volatile u32  sel;
	volatile u32  timing_sequence;
	volatile u32  none;
	volatile u32  cfg_ecc; //changed
	volatile u32  ctl_receive;
	volatile u32  status_reg1;
	volatile u32  status_reg2;
	volatile u32  cmd_reg;
	volatile u32  addr_reg;
	volatile u32  wrdata_fifo;
	volatile u32  rddata_fifo;
	volatile u32  ecc_status;
	volatile u32  cfg_dma_trans_startaddr;//new add	
	volatile u32  cfg_dma_ctrl;	//changed
	volatile u32  cfg_dma_waittime;//new add
};

#define NAND1_CE_EN             (0x1 << 0)
#define NAND1_GET_READY         (0x1 << 8)
#define NAND1_RX_DATA_DONE      (0x1 << 1)
#define REG_OP_DONE             (0x1 << 7)

#define RECEIVE_DATA_EN         (0x1 << 0)
#define WANT_READ_DATA_COUNT    (0x4 << 16)

#define RX_DATAFIFO_LEVEL       (0x4 << 16)

#define		nfc_en()	*((volatile uint32_t *)NAND_FLASH_BASE) |= 0x00010000 // 开启NFC module
#define		nfc_dis()	*((volatile uint32_t *)NAND_FLASH_BASE) &= ~0x00010000// 关闭NFC module
#define		nf_en()		*((volatile uint32_t *)(NAND_FLASH_BASE + 4)) |= 0x1  // 开NAND Flash芯片
#define		nf_dis()	*((volatile uint32_t *)(NAND_FLASH_BASE + 4)) &= ~0x1 // 关NAND Flash芯片
#define 	nf_clr_rdy()	*((volatile uint32_t *)(NAND_FLASH_BASE + 0x18)) |= NAND1_GET_READY //状态寄存器中的nand1_get_ready位

#define NAND_FLASH_PAGE_SIZE		2048
#define NAND_FLASH_OOB_SIZE		64
//===========================================================

#define		PINMUXA		(*(volatile uint32_t*)0x0050A138)
#define		PINMUXB		(*(volatile uint32_t*)0x0050A134)
#define		PINMUXC		(*(volatile uint32_t*)0x0050A130)

extern void gx_copy_bootloader(void);
void n_flash_tx_cmd(volatile struct nand * nandp,uint32_t cmd);

#endif

