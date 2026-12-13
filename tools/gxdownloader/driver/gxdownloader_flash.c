///$*************************************************************************\n
///                      CONFIDENTIAL\n  
///    Hangzhou GuoXin Science and Technology Co., Ltd.\n   
///                (C)2006, All right reserved\n 
///$*************************************************************************\n
///
/// @file    flash.c
/// @brief   flash读写接口模块
///    
/// @version 1.0
/// @author  WuWJ
/// @date    2006.11.21 
///  
///  修订说明：creation  
///**************************************************************************\n
#include "gxdownloader/gxdownloader_defs.h"
#include "gxdownloader/gxdownloader_define.h"
#include "flash.h"

///
///****************************************************************************
/// 	在flash的base_addr位置写入1Byte数据chData
///   
///		@param	base_addr flash相对地址
///		@param	chData	要写入的数据，1B
///     @return	实际写入成功的字节数
///     @see 
///     @note
///****************************************************************************
U32 Flash_ByteProg(U32 base_addr, U8 chData)
{
	int err = 0;
	U32 nLen = 1;
	err = gxflash_pageprogram(base_addr, &chData, nLen);
	if (err < 0) {
		return -1;
	}	
	return nLen;
}
///
///****************************************************************************
/// 	在flash的base_addr位置开始写入nLen Byte的数据
///   
///		@param	base_addr flash相对地址
///		@param	pBuf	要写入的数据起始地址
///		@param	nLen	要写入的数据长度
///     @return	实际写入成功的字节数
///     @see 
///     @note
///****************************************************************************
U32 Flash_Prog(U32 base_addr, U8* pBuf, U32 nLen)
{
	int err = 0;
	err = gxflash_pageprogram(base_addr, pBuf, nLen);
	if (err < 0) {
		return -1;
	}	
	return nLen;
}
///
///****************************************************************************
/// 	读取flash的base_addr位置上的1Byte的数据
///   
///		@param	base_addr flash相对地址
///     @return	返回读取的1字节数据,如果读取失败，返回0xFF
///     @see 
///     @note
///****************************************************************************
U8 Flash_ByteRead(U32 base_addr)
{
	int err = 0;
	U32 nLen = 1;
	U8 byte;
	err = gxflash_readdata(base_addr, &byte, nLen);
	if(err < 0)
	{
		return 0xFF;
	}
	return byte;
}
///
///****************************************************************************
/// 	在flash的base_addr位置开始读取nLen Byte的数据到pBuf缓冲区中
///   
///		@param	base_addr flash相对地址
///		@param	pBuf	读取的数据缓冲区起始地址
///		@param	nLen	要读取的数据长度
///     @return	实际读取成功的字节数
///     @see 
///     @note
///****************************************************************************
U32 Flash_Read(U32 base_addr, U8 *pBuf, U32 nLen)
{
	int err = 0;
	err = gxflash_readdata(base_addr, pBuf, nLen);
	if(err < 0)
	{
		return 0xFF;
	}
	return nLen;
}
///
///****************************************************************************
/// 	擦除1个bank数据,擦除成功后，此bank数据全部是0xFF,
///		擦除base_addr所在位置的bank.
///   
///		@param	base_addr flash相对地址
///     @return	返回是否擦除成功,TRUE成功，FALSE失败。
///     @see 
///     @note
///****************************************************************************
BOOL Flash_Erase(U32 base_addr)
{
	U32 len = 1;
	gxflash_erasedata(base_addr, len);
	return 0;
}

///
///****************************************************************************
/// 	锁定OTP区域，锁定成功后，不能再次写OTP区域
///   
///		@param
///     @return
///     @see 
///     @note
///****************************************************************************
void Flash_OTPLock(void)
{	
	//GXFLASH_OTPLock(FlashHandle);
}

int Flash_ProtectUnlock(void)
{
	int err = 0;
	err = gxflash_write_protect_unlock();
	return err;
}

///
///****************************************************************************
/// 	flash初始化接口
///   
///		@param	pConfig 全局参数，其中指定flash型号和接口类型(SPI or PPI)
///     @return	无
///     @see 
///     @note
///****************************************************************************
void Flash_Init(void)
{
	Flash_ProtectUnlock();
}
