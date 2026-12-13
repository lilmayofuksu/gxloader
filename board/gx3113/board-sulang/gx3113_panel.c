/*
 * =====================================================================================
 *
 *       Filename:  gx3113_panel.c
 *
 *         Author:  charle (), 
 *
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *
 * =====================================================================================
 */
#include "stdio.h"
#include "string.h"

#include "gx_api.h"
#include "ate/gxate.h"
#include "cpu_configure.h"
#include "gxhwlib_registers.h"

#define U8                                      unsigned char
#define U32                                     unsigned int

#if 1
#define GX_DBG(...)                printf( __VA_ARGS__)
#else
#define GX_DBG(...)               
#endif

static int gxpanel_isr(int irq, void *pdata)
{

    GX_DBG("enter into the gxpanel_isr function \n");

    *(volatile U32 *)(REG_BASE_RTC + 0x008)  = 0x0;
    *(volatile U32 *)(REG_BASE_RTC + 0x004) &= ~0x1;
    *(volatile U32 *)(REG_BASE_RTC + 0x000) &= ~0x2;

    GX_DBG("out   of the gxpanel_isr function \n");

    return 0;
}
static void gxpanel_init(void)
{

    configure_paging_table();

    configure_mmu_cache_open();

    return ;
}

void gx_setup_panel(void)
{

#if 0
    
    gxpanel_init();

    gx_irq_init();

    *(volatile U32 *)(REG_BASE_RTC + 0x000) |= 0x3;
    *(volatile U32 *)(REG_BASE_RTC + 0x004) |= 0x3;
    *(volatile U32 *)(REG_BASE_RTC + 0x010) = 0x10;
    
    gx_request_irq(9,gxpanel_isr,0);
#endif
    //while(1);
}

