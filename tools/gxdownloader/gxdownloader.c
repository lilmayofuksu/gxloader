///$*************************************************************************\n
///                      CONFIDENTIAL\n  
///    Hangzhou GuoXin Science and Technology Co., Ltd.\n   
///                (C)2006, All right reserved\n 
///$*************************************************************************\n
///
/// @file    main.c
/// @brief   SOC chip to receive data including FlashBoot and App from UART
///       	 and write FlashBoot and App into FLASH
///    
/// @version 1.0
/// @author  WuWJ
/// @date    2006.11.21 
/// @note 
///  修订说明：creation  
///**************************************************************************\n

/* Includes --------------------------------------------------------------- */
#include "gxdownloader/gxdownloader_define.h"
#include "gxdownloader/gxdownloader_flash.h"
#include "gxdownloader/gxdownloader_compress.h"
#include "serial.h"
#include "stdio.h"
#include "string.h"

#define SDRAM_HEAP_SIZE         (0x10000)  ///< 64KB
#define FLASH_MAX_SECTOR_SIZE   (0x20000)  ///< flash最大sector=64KB*2
#define FLASH_MIN_SECTOR_SIZE   (0x1000)   ///< flash最小sector=4KB

/* Exported Constants ----------------------------------------------------- */
/* Private types/constants ------------------------------------------------ */
/* Private Variables ------------------------------------------------------ */
U8* SDRAM_COMPRESSED_START_ADDR   = NULL;  ///<压缩的flash文件存放位置
U8* SDRAM_DECOMPRESSED_START_ADDR = NULL;  ///<解压后的数据存放起始地址
U8* SDRAM_HEAP_START              = NULL;  ///<解压所需的栈起始地址
U8* SDRAM_HEAP_END                = NULL;  ///<解压所需的栈结束地址

ConfigInfo_t ConfigInfo = {.nWork_Mode = 0, .bFastModel = 1, .nSection_Len = 4};
ConfigInfo_t *pConfigInfo = &ConfigInfo;

/* Exported Variables ----------------------------------------------------- */
/* Private Macros --------------------------------------------------------- */
/* Private Functions Prototypes ------------------------------------------- */
/* Private Functions ------------------------------------------------------ */
/* Exported Functions ----------------------------------------------------- */
///
///****************************************************************************
/// 	延时函数:时长1毫秒
///    
///     @return	无 
///     @see delayNms
///     @note
///****************************************************************************
void delay1ms(void)
{
	volatile U32 i = 0x1000;
	while(i--);
}
///
///****************************************************************************
/// 	延时函数:时长N毫秒
///    
///     @param N 毫秒值
///     @return	无 
///     @see delay1ms
///     @note
///****************************************************************************
void delayNms(U32 N)
{
	while(N--)
		delay1ms();
}
///
///****************************************************************************
/// 	向上位机发送命令
///    
///     @param commandtype 命令类型
///		@param data  上传命令参数数据
///     @return	无 
///     @see enum Command
///     @note
///****************************************************************************
void send_command(enum Command commandtype,U8 data)
{

	//命令头 0xFE
	uart_putc(0xFE);
	//命令内容 commandtype + data
	if(commandtype == RETURN_STATE)
	{
		uart_putc('c');
	}
	else if(commandtype == RETURN_PROGRESS)
	{
		uart_putc('p');
	}	
	else if(commandtype == RETURN_VERIFY_VALUE1)
	{
		uart_putc('v');
	}	
	else if(commandtype == RETURN_VERIFY_VALUE2)
	{
		uart_putc('w');
	}	
	else if(commandtype == RETURN_ERROR)
	{
		uart_putc('e');
	}	
	uart_putc(data);
	//命令尾 0xFF
	uart_putc(0xFF);
	uart_putc(0x0D);
	uart_putc(0x0A);	
}
///
///****************************************************************************
/// 	从串口得到硬件版本号,并与flash中已有版本号进行版本号比较
///    
///     @return	返回1表示可以下载，返回0表示不能下载
///     @see 
///     @note
///****************************************************************************
U32 GetHardWareVer(void)
{
	U8  chValue[8] = {0}; //串口接收到的值
	U32 nVer[2] = {0};

	//接收硬件版本号
	send_command(RETURN_STATE , STATE_GET_HARDWARE_VER);
	chValue[0] = uart_getc();
	chValue[1] = uart_getc();
	chValue[2] = uart_getc();
	chValue[3] = uart_getc();
	chValue[4] = uart_getc();
	chValue[5] = uart_getc();
	chValue[6] = uart_getc();
	chValue[7] = uart_getc();

	//如果2M完整文件，直接下
	if((*(U32 *)chValue == 0x00) && (*(U32 *)(chValue+4) == 0x00))
	{
		return 1;
	}
	//读FLASH中已有的版本号
	Flash_Read(0x20000, (U8 *)nVer, 8);
	//如果是空FLASH，可以下载
	if((nVer[0] == 0xFFFFFFFF) && (nVer[1] == 0xFFFFFFFF))
	{
		return 1; 
	}
	//版本号比较
	if((*(U32 *)chValue == nVer[0]) && (*(U32 *)(chValue+4) == nVer[1]))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}
///
///****************************************************************************
/// 	写一完整连继数据到FLASH
///    
///     @param BankStartNO 一段数据的起始bank号
///		@param BankEndNO  一段数据的结束bank号
///     @return	从BankStartNO到BankEndNO有多少个最Mini的bank数
///     @see 
///     @note
///****************************************************************************
U32 WriteFlash(U32 BankStartNO,U32 BankEndNO)
{
	U32 i = 0 , j = 0;
	U8* SrcAddr = 0;
	U32 DstAddr = 0;
	U32 MinBankNum = 0;
	
	send_command(RETURN_STATE , STATE_WRITE_FLASH);
	DstAddr = BankStartNO * FLASH_MAX_SECTOR_SIZE;
	SrcAddr = SDRAM_DECOMPRESSED_START_ADDR + BankStartNO * FLASH_MAX_SECTOR_SIZE;
	MinBankNum = (BankEndNO - BankStartNO + 1) * (FLASH_MAX_SECTOR_SIZE >> 12); //4K为一个MiniBank
	send_command(RETURN_PROGRESS , 0);	
	for( i = 0; i < MinBankNum; i++) //按4KB大小一次写入FLASH
	{
		//检测是否全是0xFF数据，是的话就不写入，因为擦除后本来就是0xFF
		for(j = 0; j < FLASH_MIN_SECTOR_SIZE; j++) 
		{
			if(*(U8 *)(SrcAddr + j) != 0xFF)
			{
				break;
			}
		}

		if(j != FLASH_MIN_SECTOR_SIZE)
		{
			Flash_Prog(DstAddr,(U8 *)SrcAddr, FLASH_MIN_SECTOR_SIZE);
		}
		
		DstAddr += FLASH_MIN_SECTOR_SIZE;
		SrcAddr += FLASH_MIN_SECTOR_SIZE;	
		send_command(RETURN_PROGRESS , (i<<7)/MinBankNum);
	}
	send_command(RETURN_PROGRESS , 128);	
	return MinBankNum;
}
///
///****************************************************************************
/// 	从串口得到被压缩过的资源数据
///    
///     @return	压缩过的资源数据长度
///     @see 
///     @note
///****************************************************************************
U32 GetResourceData(void)
{
	U32 i = 0;
	U32 nResLen = 0; //数据资源长度
	U8  chCheckValue = 0; //异或校验结果
	U8  chValue[3] = {0}; //串口接收到的值
	U8  *SrcAddr = 0;

	//取数据资源长度
	send_command(RETURN_STATE , STATE_GET_RES_LEN);
	chValue[0] = uart_getc();
	chValue[1] = uart_getc();
	chValue[2] = uart_getc();	
 	nResLen = (((U32)chValue[2]))<<16 | (((U32)chValue[1])<<8) | ((U32)chValue[0]);	
	chCheckValue = chValue[2] ^ chValue[1] ^ chValue[0];	
	//发送检验值
	send_command(RETURN_VERIFY_VALUE2, chCheckValue);
	//为接收做准备
	i = nResLen;
	//接收压缩过的数据资源
	SDRAM_COMPRESSED_START_ADDR = malloc(nResLen);
	if(SDRAM_COMPRESSED_START_ADDR == NULL)
	{
		return -1;
	}
	SrcAddr = (U8 *)(SDRAM_COMPRESSED_START_ADDR);
	//接收
	send_command(RETURN_PROGRESS , 0);	
	while(i--)
	{
		*(SrcAddr++) = uart_getc();
	}
	send_command(RETURN_PROGRESS , 128);	
	return nResLen;
}
///
///****************************************************************************
/// 	回写FLASH头尾BANK的边缘数据到flash
///    
///     @param BankStartNO 起始bank号
///		@param BankEndNO  结束bank号
///     @return	0
///     @see 
///     @note
///****************************************************************************
U32 WriteFlash_HT(U32 BankStartNO,U32 BankEndNO)
{
	U8* SrcAddr = 0;
	U32 DstAddr = 0;
	U32 Total_size = 0;

	//开始写头尾BANK边缘数据(非整个BANK)
	send_command(RETURN_STATE , STATE_WRITE_FLASH);
	//处理头BANK
	DstAddr = BankStartNO * FLASH_MAX_SECTOR_SIZE;
	SrcAddr = SDRAM_DECOMPRESSED_START_ADDR + BankStartNO * FLASH_MAX_SECTOR_SIZE;
	Total_size = pConfigInfo->nSection_Start - BankStartNO* FLASH_MAX_SECTOR_SIZE;
	Flash_Prog(DstAddr , (U8 *)SrcAddr, Total_size);
	send_command(RETURN_PROGRESS , 64);
	//处理尾BANK
	DstAddr = pConfigInfo->nSection_Start + pConfigInfo->nSection_Len;
	SrcAddr = SDRAM_DECOMPRESSED_START_ADDR + pConfigInfo->nSection_Start + pConfigInfo->nSection_Len;
	Total_size = (BankEndNO + 1) * FLASH_MAX_SECTOR_SIZE - pConfigInfo->nSection_Start - pConfigInfo->nSection_Len;
	Flash_Prog(DstAddr , (U8 *)SrcAddr, Total_size);
	send_command(RETURN_PROGRESS , 128);		
	return 0;
}
///
///****************************************************************************
/// 	读取头尾bank的边缘数据到sdram
///    
///     @param HeadAddr FLASH的头地址
///		@param TailAddr  FLASH的尾地址
///     @param BankStartNO 返回数据的起始bank号
///		@param BankEndNO  返回数据的结束bank号
///     @return	返回SDRAM的解压起始位置
///     @see 
///     @note
///****************************************************************************
U8* FlashMapping(U32 HeadAddr,U32 TailAddr , U32 *BankStartNO, U32 *BankEndNO)
{
	U32 BankAddr = 0;
	U8* DRAMAddr = SDRAM_DECOMPRESSED_START_ADDR;

	send_command(RETURN_STATE , STATE_FLASH_MAPPING);
	//移首的保护数据
	*BankStartNO = HeadAddr / FLASH_MAX_SECTOR_SIZE;
	if((HeadAddr % FLASH_MAX_SECTOR_SIZE) != 0)
	{
		BankAddr = (*BankStartNO) * FLASH_MAX_SECTOR_SIZE;
		Flash_Read(BankAddr, (U8 *)(DRAMAddr + BankAddr), HeadAddr - BankAddr);
	}
	//移尾的保护数据
	*BankEndNO = TailAddr / FLASH_MAX_SECTOR_SIZE;
	if((TailAddr % FLASH_MAX_SECTOR_SIZE) != (FLASH_MAX_SECTOR_SIZE - 1))
	{
		BankAddr = (*BankEndNO + 1) * FLASH_MAX_SECTOR_SIZE - 1;
		Flash_Read(TailAddr + 1, (U8 *)(DRAMAddr + TailAddr + 1), BankAddr - TailAddr);
	}
	return (SDRAM_DECOMPRESSED_START_ADDR + HeadAddr);	
}
///
///****************************************************************************
/// 	擦除从BankStartNO到BankEndNO的数据
///    
///     @param BankStartNO 起始bank号
///		@param BankEndNO  结束bank号
///     @return	无
///     @see 
///     @note
///****************************************************************************
void EraseFlash(U32 BankStartNO,U32 BankEndNO)
{
	U32 i = 0;
	U32 DstAddr = 0;
	U32 MinBankCount = 0;
	U8 flagVlaue = 0;

	//从MIN_SECTOR计算出MIN_SECTOR个数
	MinBankCount = ((BankEndNO - BankStartNO + 1) * (FLASH_MAX_SECTOR_SIZE >> 12)); //4K为一个MiniBank
	//开始擦除FLASH		
	send_command(RETURN_STATE , STATE_ERASE_FLASH);
	//打标记
	DstAddr = BankStartNO * FLASH_MAX_SECTOR_SIZE;
	for(i = 0; i < MinBankCount ; i++)
	{
		Flash_ByteProg(DstAddr, flagVlaue);
		DstAddr += FLASH_MIN_SECTOR_SIZE;
	}
	//按标记擦除一个BANK
	DstAddr = BankStartNO * FLASH_MAX_SECTOR_SIZE;
	for(i = 0; i < MinBankCount ; i++)
	{
		if(Flash_ByteRead(DstAddr) == flagVlaue)
		{
			Flash_Erase(DstAddr);
		}		
		DstAddr += FLASH_MIN_SECTOR_SIZE;
		if((i & 3) == 0)
		{
			send_command(RETURN_PROGRESS , (i << 7 ) / MinBankCount);
		}
	}
	send_command(RETURN_PROGRESS , 128);
}
///
///****************************************************************************
/// 	DUMP时上传FLASH中的数据,4K为一包上传
///    
///     @return	无
///     @see 
///     @note
///****************************************************************************
void DumpData(void)
{
	U32 i, j;
	U8* pAddr;
	U32 base_addr;
	U32 nLen;

	pAddr = (U8 *)SDRAM_COMPRESSED_START_ADDR;	
	base_addr = pConfigInfo->nSection_Start;
	//一次上传4KB
	for(i = 0; i < (pConfigInfo->nSection_Len>>12); i++)
	{
		Flash_Read(base_addr, pAddr, 0x1000);//读取4KB
		for(j = 0; j < 0x1000; j++)//上传
		{
			uart_putc(*(pAddr + j));
		}
		base_addr += 0x1000;
	}
	//上传余下的
	nLen = pConfigInfo->nSection_Start + pConfigInfo->nSection_Len - base_addr;
	Flash_Read(base_addr, pAddr, nLen);
	for(j = 0; j < nLen; j++)//上传
	{
		uart_putc(*(pAddr + j));
	}
}
///
///****************************************************************************
///		保护区域处理
///    
///     @param nPstart 保护区域起始位置
///		@param nPlen   保护区域长度
///		@param start   将要烧写的起始位置
///		@param len     将要烧写的长度
///     @return	无
///     @see 
///     @note
///****************************************************************************
void SaveGuardFlashZone(U32 *nPstart, U32 *nPlen, U32 start, U32 len)
{
    //计算是否命中保护区域
    if(start >= *nPstart)
    {
        if(start - *nPstart > *nPlen)
        {
            *nPlen = 0;
            return;
        }                            
        else
        {
            *nPstart = start;
            *nPlen = *nPstart + *nPlen - start;
            if(*nPlen > len) *nPlen = len;
        }
    }
    else
    {
        if((start + len) < *nPstart)
        {
            *nPlen = 0;
            return;
        }
        else
        {
            if((start + len) < (*nPstart + *nPlen)) *nPlen = start + len - *nPstart;
        }
    }

    Flash_Read(*nPstart, (U8 *)(SDRAM_DECOMPRESSED_START_ADDR + *nPstart), *nPlen);
}
///
///****************************************************************************
///		主函数，完成下载，上传，擦除三个工作。
///    
///     @return	0
///     @see 
///     @note
///****************************************************************************
int main_downloader(void)
{
	U8 chValue0 = 0, chValue1 = 0 , chValue2 = 0, chValue3 = 0, i; 
	U32 nResLen = 0; //数据资源长度
	U32 nDecompressedLen = 0; //数据资源解压后的长度
	U8* nDecompressedAddr = 0; //解压的起始地址
	U32 BankStartNO = 0;
	U32 BankEndNO = 0;	
	U8* SrcAddr = (U8*)pConfigInfo;

	///执行解压函数(decompress_kernel)返回值(成功解压的长度)
	U32 nDecompressedNum = 0;	///add 2010 09

	//uart_init();
	
	//等待几百ms，因为在OS启动时，也会向串口打印，和下载器的命令有冲突，
	//会把指令头1字节0xFE吞掉。还不知道原因，先用延时打印解决，让OS领导先走
	delayNms(1000); 
	
	//接收全局参数	
	send_command(RETURN_STATE, STATE_RECEIVE_REV_PARA);
	for(i=0; i<sizeof(ConfigInfo_t); i++) *(SrcAddr++) = uart_getc();
	
	//初始化FLASH
	Flash_Init();

	switch(pConfigInfo->nWork_Mode)
	{
		case FLASH_DOWNLOAD:
		{
			//从串口得到被压缩过的资源数据
			nResLen = GetResourceData();
			if(nResLen == -1)
			{
				send_command(RETURN_ERROR, STATE_MEM_SIZE_ERR);
				return 0;
			}
			
			if(pConfigInfo->bFastModel) //快速模式用于ID烧写
			{
				SDRAM_DECOMPRESSED_START_ADDR = malloc(pConfigInfo->nSection_Start + pConfigInfo->nSection_Len+FLASH_MAX_SECTOR_SIZE);
				Flash_Prog(pConfigInfo->nSection_Start,(U8 *)SDRAM_COMPRESSED_START_ADDR, pConfigInfo->nSection_Len);
				nDecompressedLen = pConfigInfo->nSection_Len;
				memcpy((U8 *)SDRAM_DECOMPRESSED_START_ADDR + pConfigInfo->nSection_Start, (U8 *)SDRAM_COMPRESSED_START_ADDR, nDecompressedLen);
			}
			else
			{
				//取解压后的长度，压缩包的未4位就是解压后的长度,但大小端是PC的格式
				chValue0 = *(U8 *)(SDRAM_COMPRESSED_START_ADDR + nResLen - 4);
				chValue1 = *(U8 *)(SDRAM_COMPRESSED_START_ADDR + nResLen - 3);
				chValue2 = *(U8 *)(SDRAM_COMPRESSED_START_ADDR + nResLen - 2);
				chValue3 = *(U8 *)(SDRAM_COMPRESSED_START_ADDR + nResLen - 1);
			 	nDecompressedLen = (((U32)chValue3))<<24 |(((U32)chValue2))<<16 | (((U32)chValue1)<<8) | ((U32)chValue0);		

				if(nDecompressedLen == 0)
				{
					send_command(RETURN_ERROR, STATE_DECOMPRESS_ERR);
					return 0;
				}

				SDRAM_DECOMPRESSED_START_ADDR = malloc(pConfigInfo->nSection_Start + pConfigInfo->nSection_Len+FLASH_MAX_SECTOR_SIZE);
				if(SDRAM_DECOMPRESSED_START_ADDR == NULL)
				{
					send_command(RETURN_ERROR, STATE_MEM_SIZE_ERR);
					return 0;
				}
				
				//计算FALSH的哪块BANK要写入数据,读取头尾BANK数据到SDRAM
				nDecompressedAddr = FlashMapping(pConfigInfo->nSection_Start, 
												 pConfigInfo->nSection_Start + nDecompressedLen - 1,  
												 &BankStartNO, 
												 &BankEndNO);

				SDRAM_HEAP_START = malloc(SDRAM_HEAP_SIZE);
				if(SDRAM_HEAP_START == NULL)
				{
					send_command(RETURN_ERROR, STATE_MEM_SIZE_ERR);
					return 0;
				}
				
				// 解压
				nDecompressedNum = decompress_kernel((ulg)SDRAM_COMPRESSED_START_ADDR,
					(ulg)(SDRAM_COMPRESSED_START_ADDR + nResLen),
					(ulg)nDecompressedAddr, 
					(ulg)SDRAM_HEAP_START, 
					(ulg)SDRAM_HEAP_START+SDRAM_HEAP_SIZE);	

				if(nDecompressedNum != nDecompressedLen)
				{
					send_command(RETURN_ERROR, STATE_DECOMPRESS_ERR);
					return 0;
				}

                //如果有保护区域则保留之
				if (pConfigInfo->nPLen != 0)
				{
					SaveGuardFlashZone(&(pConfigInfo->nPStart), &(pConfigInfo->nPLen), pConfigInfo->nSection_Start, nDecompressedLen);
				}
				//擦除FLASH	
				EraseFlash(BankStartNO , BankEndNO);
				//写FLASH	
				WriteFlash(BankStartNO , BankEndNO);
			}
			//校验写入的数据是否正确
			{				
				int cmp = 0;
				U32 flash_addr = pConfigInfo->nSection_Start;
				U8* mem_addr = SDRAM_DECOMPRESSED_START_ADDR + pConfigInfo->nSection_Start;
				U32 checklen = 64;  //默认只检验每个段的头64B
				U32 seglen;         //每个分段长度
				U32 cmpNum=0;       //比较次数
				U8 buf[64];

				if(nDecompressedLen < 64)
				{
					checklen = nDecompressedLen;
					seglen = nDecompressedLen;
					cmpNum = 1;
				}
				else if(nDecompressedLen < 64*64)
				{
					seglen = 64;
					cmpNum = (nDecompressedLen>>6);
				}
				else
				{
					seglen = (nDecompressedLen>>6);  //检验(最多)64次
					cmpNum = 64;
				}

				while(cmpNum--)
				{
					Flash_Read(flash_addr, buf, checklen);
					cmp |= memcmp((void *)buf, (void *)mem_addr, checklen);
					flash_addr += seglen;
					mem_addr += seglen;					
				}
				
				if(cmp != 0)
				{
					send_command(RETURN_ERROR, STATE_FLASH_ERR);
					return 0;
				}
			}

			if(pConfigInfo->bOTPZone == 0xFF)
			{
				Flash_OTPLock();
			}
			break;
		}
		case FLASH_ERASE:
		{
			SDRAM_DECOMPRESSED_START_ADDR = malloc(pConfigInfo->nSection_Start + pConfigInfo->nSection_Len+FLASH_MAX_SECTOR_SIZE);
			if(SDRAM_DECOMPRESSED_START_ADDR == NULL)
			{
				send_command(RETURN_ERROR, STATE_MEM_SIZE_ERR);
				return 0;
			}
			
			//计算FALSH的哪块BANK要写入数据,读取头尾BANK数据到SDRAM
			nDecompressedAddr = FlashMapping(pConfigInfo->nSection_Start, 
											 pConfigInfo->nSection_Start + pConfigInfo->nSection_Len - 1,  
											 &BankStartNO, 
											 &BankEndNO);

             //如果有保护区域则保留之
			if (pConfigInfo->nPLen != 0)
			{
				SaveGuardFlashZone(&(pConfigInfo->nPStart), &(pConfigInfo->nPLen), pConfigInfo->nSection_Start, pConfigInfo->nSection_Len);
			}
			//擦除FLASH		
			EraseFlash(BankStartNO , BankEndNO); 
			//写FLASH头尾BANK的边缘数据	
			WriteFlash_HT(BankStartNO , BankEndNO);
            //写回保护区域数据
            if (pConfigInfo->nPLen != 0)
            {
                Flash_Prog(pConfigInfo->nPStart, (U8 *)(SDRAM_DECOMPRESSED_START_ADDR+pConfigInfo->nPStart), pConfigInfo->nPLen);
            }
            break;
		}
		case FLASH_DUMP:
		{
			send_command(RETURN_STATE , STATE_DUMP_DATA);
			uart_getc();//delayNms(1000);			
			SDRAM_COMPRESSED_START_ADDR = malloc(0x1000);
			if(SDRAM_COMPRESSED_START_ADDR == NULL)
			{
				send_command(RETURN_ERROR, STATE_MEM_SIZE_ERR);
				return 0;
			}
			DumpData();
			uart_getc();//delayNms(200000);
			break;
		}
		default:
			break;
	}
	send_command(RETURN_STATE , STATE_OVER);

	//跳转到ROM中运行 (reboot)
	//uart_getc();//sleep(1000);
	//asm volatile("lrw r10,0x00000000;"
	//			 "ld  r3 ,(r10)     ;"
	//			 "jmp r3            ;");

	return 0;
}
/* End of file -------------------------------------------------------------*/

