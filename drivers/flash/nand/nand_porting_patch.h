/*
 * =====================================================================================
 *
 *       Filename:  nand_porting_patch.h
 *
 *    Description:  add this file in order to improve the nand driver porting convenience 
 *       Compiler:  gcc
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *	Release History
 *  Version				Date				Author				Description
 *	  1.0			   20121114				huangjb			       add
 * =====================================================================================
 */
#include "types.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

void WATCHDOG_RESET(void);

uint32_t __div64_32(uint64_t *n, uint32_t base);

#ifndef GFP_KERNEL
#define GFP_KERNEL			0
#endif
void *kzalloc(size_t size,size_t flags);

