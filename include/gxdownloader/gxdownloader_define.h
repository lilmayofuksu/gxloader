/* Define to prevent recursive inclusion */
#ifndef _GX_DEFINE_H_
#define _GX_DEFINE_H_

/* Includes --------------------------------------------------------------- */
#include "gxdownloader_defs.h"

/* Cooperation with C and C++ */
#ifdef __cplusplus
extern "C" {
#endif

/* Exported Types --------------------------------------------------------- */
///片外SRAM的大小
typedef enum sdram_size_e
{
	SDRAM_64Mbit = 0,
	SDRAM_128Mbit,
	SDRAM_256Mbit,
	SDRAM_512Mbit,
}sdram_size_t;

///晶振值
typedef enum xtal_e
{
	XTAL_27MHZ   = 27000,
    XTAL_13_5MHZ = 13500,
    XTAL_16MHZ   = 16000,
    XTAL_12MHZ   = 12000,
    XTAL_8MHZ    = 8000,
	XTAL_4MHZ    = 4000
}xtal_t;

/// flash接口类型
/// @see pConfigInfo->nFlash_Interface
typedef enum flash_type_e
{
	SFLASH = 0, ///<串行FLASH
	PFLASH = 1, ///<并行FLASH
	NFLASH = 2, ///<nand Flash
}flash_type_t;

///片外SRAM的类型,有SRAM和DDRAM之分
typedef enum Ram_type_e
{
	DDRAM = 0,
	SDRAM = 1,
}Ram_type_t;

///SOC芯片支持的SRAM类型
typedef enum chip_type_e
{
    CHIP_SDR     = 0,
    CHIP_SDR_DDR = 1,
}chip_type_t;

///SOC芯片复位类型，分冷复位和热复位
typedef enum rst_type_e
{
    RST_COLD = 0,
    RST_HOT  = 1,
}rst_type_t;

///RAM工作类型
typedef enum sdram_model_e
{
	FULL_PAGE = 0,
	BURST     = 1,
}sdram_model_t;

///芯片参数
typedef struct chip_para_s
{
    xtal_t xtal;               ///< 晶振值  
    chip_type_t chip_type;     ///< SOC芯片支持的SRAM类型
    U8 chip_model;             ///< SOC芯片类型,如GX3001,GX6201...
    U8 sdram_phase;
    U8 sdram_dly;
    U8 sdram_pad;
	sdram_size_t sdram_size;  ///< 片外SRAM的大小
	flash_type_t flash_type;  ///< flash接口类型
    Ram_type_t ram_type;      ///< 片外SRAM的类型,有SRAM和DDRAM之分
    rst_type_t rst_type;      ///< SOC芯片复位类型，分冷复位和热复位
    sdram_model_t sdram_model;///< RAM工作类型
}chip_para_t;

/* Exported Variables ----------------------------------------------------- */
/// 全局参数
typedef struct ConfigInfo_s
{
	U32 nWork_Mode : 8;       ///< 工作模式: 0:download; 1:erase; 2:dump
	U32 nChip_Type : 8;       ///< 芯片选择: 0:GX3001; 1:GX6102 ...
	U32 nXtal      : 16;      ///< 晶振值(KHz): 4000,8000...27000
	
	U32 nFlash_Interface : 8; ///< flash接口: 0:SPI Flash; 1: Parallel Flash
	U32 nDRAM_Type       : 8; ///< 片外SRAM:  0:DDRAM;	1: SDRAM
	U32 nDRAM_Size       : 8; ///< 片外SRAM大小: 0: 64Mbit; 1: 128Mbit; 2: 256Mbit; 3: 512Mbit
	U32 nMix_Type        : 8; ///< spi flash的管脚复用类型
	
	U32 nSection_Start;	      ///< 下载到flash的位置
	U32 nSection_Len;         ///< 下载到flash的数据长度

	U32 nFlash_Model    : 8;  ///< FLASH类型;
	U32 nSdramModel     : 8;  ///< SDRAM工作模式: full-page;burst
	U32 bFastModel      : 8;  ///< 写flash快速模式，接收的数据必须是非压缩文件，不校验flash中原数据是什么，假定他都是0xFF,直接写flash
	U32 bOTPZone        : 8;  ///< 是否操作OTP区域,=0表示不对OTP操作，>0对于OTP操作，=0xFF写完后lock-down

	U32 nPStart;              ///< 保护区域起始位置	
	U32 nPLen;                ///< 保护区域长度
} ConfigInfo_t;

/// 下载器工作模式
/// @see pConfigInfo->nWork_Mode
enum WorkFlags
{
	FLASH_DOWNLOAD, ///< 下载flash数据
	FLASH_ERASE,    ///< 擦除flash数据
	FLASH_DUMP,     ///< 上传flash数据到上位机
};

/// 返回命令类型
enum Command
{
	RETURN_STATE,         ///<向上位机发送当前运行状态
	RETURN_PROGRESS,      ///<向上位机发送当前进度
	RETURN_VERIFY_VALUE1, ///<向上位机发送校验值
	RETURN_VERIFY_VALUE2, ///<向上位机发送校验值
	RETURN_ERROR,         ///<向上位机发送致命错误信息
};

/// 返回下载器状态
enum state
{
	STATE_START_RUN          = 'A',
	STATE_RECEIVE_SDRAM_CODE = 'B',
	STATE_RECEIVE_REV_PARA   = 'C', ///<接收全局参数
	STATE_GET_RES_LEN        = 'D',
	STATE_FLASH_MAPPING      = 'F',
	STATE_DUMP_DATA          = 'G',		
	STATE_ERASE_FLASH        = 'H',		
	STATE_WRITE_FLASH        = 'I',
	STATE_GET_HARDWARE_VER   = 'V',
	STATE_HARDWARE_VER_ERR   = 'P',
	STATE_OVER               = 'O',
	STATE_DECOMPRESS_ERR     = 'N', ///<解压出错 add 2010 09
	STATE_FLASH_ERR          = 'M', ///<flash初始化失败
	STATE_MEM_SIZE_ERR 		 = 'K', ///<内存操作不足溢出错误
};
/* Exported Macros -------------------------------------------------------- */
/* Exported Functions ----------------------------------------------------- */

#ifdef __cplusplus
}
#endif

#endif /* _GX_DEFINE_H_ */
/* End of file -------------------------------------------------------------*/

