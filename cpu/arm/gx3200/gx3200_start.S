/*****************************************
  Copyright (c) 2002-2003
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#define __ASSEMBLY__

#include <config.h>

@ In fact, sram size is 16KB 
#define SRAM_STACK_BASE 0x201ffc

#define Mode_USR        0x10
#define Mode_FIQ        0x11
#define Mode_IRQ        0x12
#define Mode_SVC        0x13
#define Mode_ABT        0x17
#define Mode_UNDEF      0x1B
#define Mode_SYS        0x1F    @ available on ARM Arch 4 and later

#define I_Bit           0x80    @ when I bit is set, IRQ is disabled
#define F_Bit           0x40    @ when F bit is set, FIQ is disabled

	.text
	.code 32
	.align 0

	.global BOOTROM_VALID_FLAG  
	.global stage0_start 		@ EXPORT entry for gdb
	.global ResetEntry   		@ EXPORT entry for flash

BOOTROM_VALID_FLAG:
	.long 0x55aa55aa          	@ The bootloader valid flag for nationalchip bootrom
@ initialize Flash | PLL | Cache | MMU, etc
@ After hard reset, CPU operates at 27MHz

stage0_start:

@ set the cpu to SVC32 mode
	mrs	r0, cpsr
	bic	r0, r0, #0x1f
	orr	r0, r0, #0xd3 @ set as svc mode
	orr r0, r0, #0xc0 @ disable IRQ|FIQ
	msr	cpsr, r0

@ disable MMU and Enable I/D cache (only using virtual address for ATE/DMA interrupts)
	/*
	 *Disable and clear caches        
	 */

	mrc     p15 , 0,r0,c1,c0,0           //write control reg        
	bic     r0,r0,#0x1000              // disable ICache        
	bic     r0,r0,#0x000f              // disable DCache, write  buffer,    

	/*
	 *MMU and alignment faults        
	 */
	mcr     p15,0,r0,c1,c0,0        
	nop        
	nop        
	mov     r0,#0               
	mov     r1,#0               
	mcr     p15, 0, r1, c7, c5, 0       // flush I cache        
	mcr     p15, 0,r0, c7, c6, 0           // clear data cache

	/*
	 *Enable I-Cache D-Cache        
	 */
	mrc     p15 , 0,r0,c1,c0,0                   
	orr	r0, r0, #0x00001000	/* set bit 12 (I) I-Cache */
	orr	r0, r0, #0x00000004	/* set bit 2 (D) D-Cache */
	mcr	p15, 0, r0, c1, c0
	nop
	nop

	@ set sp in sram
	ldr sp, =SRAM_STACK_BASE


	@  mask all IRQs by setting all bits in the INTMR - default
	ldr r1, =(REG_INTC_BASE + INTC_irq_MASK)
	mov r2, #0xffffffff
	str r2, [r1]
	ldr r1, =(REG_INTC_BASE + INTC_irq_MASK_HI)
	str r2, [r1]

	@ TODO: mask all FIQs

	@ set clock MUX
#    tst	pc, #(SRAM_STACK_BASE)

	tst	pc, #0x80000000
	bne	finish_setup_dram

############## reset av modules liangjian
    ldr r1, =0x0050a000 
    ldr r2, =0x0050a1c0 
    ldr r3, =0x0050a00c
    ldr r4, =0x0050a1d0
    ldr r5, =0xffffffff
    str r5, [r1] 
    str r5, [r2] 
    str r5, [r3] 
    str r5, [r4] 
    mov r1,r1
    mov r1,r1
    mov r1,r1
    ldr r5, =0x0
    str r5, [r1] 
    str r5, [r2] 
    str r5, [r3] 
    str r5, [r4] 
############## liangjian
	bl	gx_setup_pll_controller
	bl	gx_copy_bootloader

	finish_setup_dram:

#if 0
#    
## @ddr detect
#
	ldr r5, =(DETECT_DRAM64_BASE)
	ldr r4, =0x55aa55aa
	str r4, [r5]
	ldr r6, [r5]
	cmp r6, r4
	bne ddr_64
	ldr r5, =(DETECT_DRAM128_BASE)
	str r4, [r5]
	ldr r6, [r5]
	cmp r6, r4
	bne ddr_128
	ldr r5, =(DETECT_DRAM256_BASE)
	str r4, [r5]
	ldr r6, [r5]
	cmp r6, r4
	bne ddr_256
	ldr r5, =(DETECT_DRAM512_BASE)
	str r4, [r5]
	ldr r6, [r5]
	cmp r6, r4
	bne ddr_512
	ldr r5, =(DETECT_DRAM1024_BASE)
	str r4, [r5]
	ldr r6, [r5]
	cmp r6, r4
	bne ddr_1024
	ldr r5, =(DETECT_DRAM2048_BASE)
	str r4, [r5]
	ldr r6, [r5]
	cmp r6, r4
	bne ddr_2048
#       
## @ddr dram_config
#
	ddr_64:
	ldr r4, =8

	ddr_128:
	ldr r4, =16

	ddr_256:
	ldr r4, =32

	ddr_512:
	ldr r4, =64

	ddr_1024:
	ldr r4, =128
	
	ddr_2048:
	ldr r4, =256
#endif

	@ --- Initialise stack pointer registers

	@ Enter IRQ mode and set up the IRQ stack pointer
	ldr r0, =(ALLMODE_STACKTOP - FM_IRQHANDLER_STACKTOP_IRQ)
	msr CPSR_c, #Mode_IRQ | I_Bit | F_Bit
	mov sp, r0

	@ Enter FIQ mode and set up the FIQ stack pointer

	ldr r0, =(ALLMODE_STACKTOP - FM_IRQHANDLER_STACKTOP_FIQ)
	msr CPSR_c, #Mode_FIQ | I_Bit | F_Bit @ No interrupts
	mov sp, r0

	@ Enter SYS mode and set up the SYS stack pointer

	ldr r0, =(ALLMODE_STACKTOP - FM_IRQHANDLER_STACKTOP_SYS)
	msr CPSR_c, #Mode_SYS | I_Bit | F_Bit @ No interrupts
	mov sp, r0

	@ Enter UNDEF mode and set up the stack pointer

	ldr r0, =(ALLMODE_STACKTOP - FM_IRQHANDLER_STACKTOP_UNDEF)
	msr CPSR_c, #Mode_UNDEF | I_Bit | F_Bit @ No interrupts
	mov sp, r0

	@ Now change to SVC mode again and setup SVC mode stack

	ldr r0, =ALLMODE_STACKTOP
	msr CPSR_c, #Mode_SVC @ Enable interrupts
	mov sp, r0


	mov r0 , r4


	@ jump to C entry in the RAM

	ldr pc, __c_entry

	ResetEntry:
	ldr pc, __reset            		@ ResetHandler
	ldr pc, __undefined_instruction	@ handler for Undefined mode
	ldr pc, __software_interrupt	@ handler for SWI interrupt
	ldr pc, __prefetch_abort		@ handler for PAbort
	ldr pc, __data_abort			@ handler for DAbort
	ldr pc, __not_used				@ reserved
	ldr pc, __irq					@ handler for IRQ interrupt 
	ldr pc, __fiq					@ handler for FIQ interrupt

	@ 8 exception vectors for MMU-enabled mode
	__reset:
	.long stage0_start
	__undefined_instruction:
	.long HandlerUndef
	__software_interrupt:
	.long HandlerSWI
	__prefetch_abort:
	.long HandlerPabort
	__data_abort:
	.long HandlerDabort
	__not_used:
	.long 0
	__irq:
	.long HandlerIRQ
	__fiq:
	.long HandlerFIQ

	__c_entry:
#ifndef CONFIG_ENABLE_LIB
	.long entry
#else
	.long main
#endif
	HandlerUndef:
sub	sp,sp,#4        	@ decrement sp(to store jump address)
	stmfd	sp!,{r0}        @ PUSH the work register to stack(lr does't push because it return to original address)
	ldr     r0,=HandleUndef @ load the address of HandleXXX to r0
	ldr     r0,[r0]         @ load the contents(service routine start address) of HandleXXX
	str     r0,[sp,#4]      @ store the contents(ISR) of HandleXXX to stack
ldmfd   sp!,{r0,pc}     @ POP the work register and pc(jump to ISR)

	HandlerSWI:
	sub	sp,sp,#4        	
	stmfd	sp!,{r0}        
	ldr     r0,=HandleSWI
	ldr     r0,[r0]         
	str     r0,[sp,#4]      
	ldmfd   sp!,{r0,pc}     

HandlerPabort:
sub	sp,sp,#4        	
stmfd	sp!,{r0}        
ldr     r0,=HandlePabort
ldr     r0,[r0]         
str     r0,[sp,#4]      
ldmfd   sp!,{r0,pc}     

HandlerDabort:
sub	sp,sp,#4        	
stmfd	sp!,{r0}        
ldr     r0,=HandleDabort
ldr     r0,[r0]         
str     r0,[sp,#4]      
ldmfd   sp!,{r0,pc}     

HandlerIRQ:
stmdb 	sp!, { r0 - r12, lr }     	@ save r0 - r12, lr
mov		lr, pc
ldr		pc, =gx_irq_handler         @ you can also use 'bl gx_irq_handler'
ldmia 	sp!, { r0 - r12, lr }     	@ restore r0 - r12, lr
subs 	pc, lr, #4                 	@ return

HandlerFIQ:
stmdb 	sp!, { r0 - r7, lr }      	@ save r0 - r7
mov		lr, pc
ldr		pc, =gx_fiq_handler         @ you can also use 'bl gx_fiq_handler'
ldmia 	sp!, { r0 - r7, lr }      	@ restore r0 - r7, lr
subs 	pc, lr, #4                 	@ return

