#ifndef __FLASH_H__
#define __FLASH_H__

#include "gxdownloader/gxdownloader_defs.h"
void Flash_Init(void);
U8 Flash_ByteRead(U32 base_addr);
U32 Flash_Read(U32 base_addr, U8 *pBuf, U32 nLen);	
U32 Flash_ByteProg(U32 base_addr, U8 chData);
U32 Flash_Prog(U32 base_addr, U8* pBuf, U32 nLen);
BOOL Flash_Erase(U32 base_addr);
void Flash_OTPLock(void);

#endif

