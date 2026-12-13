/*
 * =====================================================================================
 *
 *       Filename:  gx_api.h
 *
 *    Description:  common interface for api function
 *
 *        Version:  1.0
 *        Created:  04/28/2011 12:15:29 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  charle, 
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *
 * =====================================================================================
 */
#ifndef __BOOTLOADER_GXAPI_H
#define __BOOTLOADER_GXAPI_H

#if defined(CONFIG_ARCH_ARM_GX3113)
#include "gx3113_api.h"
#include "gx3113_show_logo_reg.h"
#elif defined(CONFIG_ARCH_ARM_GX3200)
#include "gx3200_api.h"
#elif defined(CONFIG_ARCH_CKMMU_GX3201)
#include "gx3201_api.h"
#elif defined(CONFIG_ARCH_ARM_GX6107)
#include "gx6107_api.h"
#endif


#define SECTION_SRAM __attribute__((section(".sram")))
void gx_print_allregisters(void);
//
// interrupt / fast interrupt control
//

void dcache_flush(void);
// Interrupt
void gx_mask_irq(unsigned int irq);
void gx_unmask_irq(unsigned int irq);
int gx_irq_status(unsigned int irq);
void gx_irq_wait(unsigned int irq);

typedef int (*irq_handler_t) (int irq, void *pdata);
void gx_irq_init(void);
void gx_mask_fiq(unsigned int fiq);
void gx_unmask_irq(unsigned int irq);

void gx_enable_irq(void);
void gx_disable_irq(void);
int gx_irqenabled(void);
void gx_request_irq(int irq, irq_handler_t handler, void *pdata);
void gx_free_irq(int irq);

// Fast Interrupt
void gx_fiq_init(void);
void gx_mask_fiq(unsigned int fiq);
void gx_unmask_fiq(unsigned int fiq);
int gx_fiq_status(unsigned int fiq);
void gx_fiq_wait(unsigned int fiq);

// Fast Interrupt handler
typedef void (*fiq_handler_t) (int fiq, void *pdata);
void gx_enable_fiq(void);
void gx_clf(void);
void gx_request_fiq(int fiq, fiq_handler_t handler, void *pdata);
void gx_free_fiq(int fiq);
void hide_logo(void);

enum cvbs_mode_enum {
	G_PAL,
	G_PAL_M,
	G_PAL_N,
	G_PAL_NC,
	G_NTSC_M,
	G_NTSC_443,
};
enum ypbpr_hdmi_mode_enum {
	G_YPBPR_HDMI_480I,
	G_YPBPR_HDMI_480P,
	G_YPBPR_HDMI_576I,
	G_YPBPR_HDMI_576P,
	G_YPBPR_HDMI_720P_50HZ,
	G_YPBPR_HDMI_720P_60HZ,
	G_YPBPR_HDMI_1080I_50HZ,
	G_YPBPR_HDMI_1080I_60HZ,
	G_YPBPR_HDMI_1080P_50HZ,
	G_YPBPR_HDMI_1080P_60HZ,	
};
void platform_show_logo(unsigned char *logo_buf, unsigned int logo_size, enum cvbs_mode_enum cvbs_mode, enum ypbpr_hdmi_mode_enum ypbpr_hdmi_mode);
#endif

