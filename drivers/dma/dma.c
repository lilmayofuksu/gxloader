#include "stdio.h"
#include "string.h"

#include <rtc.h>
#include "types.h"

//#define DMA_CPU_TOGETHER
#define DMA_INT_MODE


#define MByte	(1024*1024)
#define KByte	(1024)
#define NTIMES	(100)

#define HLINE "---------------------------------------------------------------------\n"

static unsigned long	copy_avgtime = 0;
static unsigned long	copy_maxtime = 0;
static unsigned long	copy_mintime = 0;
#ifdef DMA_CPU_TOGETHER
static unsigned long	copy_avgtime2 = 0;
static unsigned long	copy_maxtime2 = 0;
static unsigned long	copy_mintime2 = 0;
#endif

static unsigned int copy_bytes = (1 * MByte * sizeof(char));

#ifdef CONFIG_ARCH_ARM
/* DMA is useless, EDMA is useful */
#define DMA_BASE_ADDR         0x508000
#define DMA_HIGHT_BASE_ADDR   0x509000
#elif defined(CONFIG_ARCH_CK)
#define DMA_HIGHT_BASE_ADDR   0x200e0000
#endif

#define SDRAM_SRC_ADDR     (DRAMBASE+0x1000000)
#define SDRAM_DST_ADDR     (SDRAM_SRC_ADDR + copy_bytes)

#define MEM_SDRAM_SRC_ADDR (DRAMBASE+0x2000000)
#define MEM_SDRAM_DST_ADDR (MEM_SDRAM_SRC_ADDR + copy_bytes)


#ifdef DMA_INT_MODE
#ifdef CONFIG_ARCH_ARM
#define GX_DMA_IRQ 23
#elif defined(CONFIG_ARCH_CK)
#define GX_DMA_IRQ 13
#endif

typedef int (*irq_handler_t) (int irq, void *pdata);
extern void gx_request_irq(int irq, irq_handler_t handler, void *pdata);
extern void gx_irq_init(void);
extern void gx_free_irq(int irq);
unsigned long	times[NTIMES];
unsigned int loop = 0;
volatile unsigned int flag = 0; /* MUST: define 'volatile' for arm-elf-gcc */
extern void configure_mmu_cache(void);
extern void configure_paging_table(void);

int dma_isr(int irq, void *pdata)
{
	unsigned long status = *(volatile unsigned long*)(DMA_HIGHT_BASE_ADDR+0x00);
	/* clear INT */
	*(volatile unsigned long*)(DMA_HIGHT_BASE_ADDR+0x00) = status;

	if (!(status&(1<<31)))
	{
		printf("Invalid DMA interrupt, status: %08x\n", status);
		return -1;
	}

	//printf("[loop %d] DMA done interrupt, status: %08x\n", loop, status);

	/* DMA done */
	times[loop] = gxos_get_rtc_time_ms() - times[loop];
	loop++;
	flag = 1;

	return 0;
}
#endif

extern unsigned long g_mmu_initialized;

int bootmenu_dma(int argc, char *argv[])
{
	unsigned int k;
	unsigned int i;
	RtcDateTime_t     DateTime;
	unsigned long *src_addr = (unsigned long *)SDRAM_SRC_ADDR;
	unsigned long *dst_addr = (unsigned long *)SDRAM_DST_ADDR;
	unsigned int j= 0x67;
	unsigned long isError = 0;
#ifdef DMA_CPU_TOGETHER
	unsigned long	times2[NTIMES];
#endif
#ifndef DMA_INT_MODE
	unsigned long	times[NTIMES];
#endif

	for(i = 0; i<(copy_bytes >> 2);i++)
	{
		*dst_addr++ = 0x0;
		*src_addr++ = (j + i+0x11223344);
	}

#ifdef CONFIG_ARCH_ARM
	configure_paging_table();
	configure_mmu_cache();
#endif

#ifdef DMA_INT_MODE
	gx_request_irq(GX_DMA_IRQ, dma_isr, 0);
#endif
	rtc_init(RTC_CLOCK_27MHZ,0,0,0);

	//启动RTC实时时钟.
	rtc_time_stop();
	DateTime.TmYear = 0x0;
	DateTime.TmMonth = 0x0;
	DateTime.TmDay = 0x0;
	DateTime.TmWeek = 0x0;
	DateTime.TmHour = 0x0;
	DateTime.TmMin = 0x0;
	DateTime.TmSec= 0x0;
	DateTime.TmMs= 0;
	DateTime.TmUs= 0;
	rtc_time_write(&DateTime);
	rtc_time_start();

	/* --- SETUP --- determine precision and check timing --- */

#ifdef DMA_CPU_TEST_MEMCPY_WORD
	printf("DMA in WORD transfer mode.\n");
#elif defined(DMA_CPU_TEST_MEMCPY_HALFWORD)
	printf("DMA in HALF-WORD transfer mode.\n");
#else
	printf("DMA in BYTE transfer mode.\n");
#endif
#ifdef DMA_INT_MODE
	printf("checking DMA done in INTERRUPT mode.\n");
#else
	printf("checking DMA done in POLLING mode.\n");
#endif

	printf("Copy Total Size -- %d MByte.\n",(copy_bytes/(1024*1024)));
	printf("Each test running %d times\n\n", NTIMES);
	//printf("DMA INT_CTRL: %08x\n", *(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x00));

	/*	--- MAIN LOOP --- repeat test cases NTIMES times --- */
	for (k=0; k<NTIMES; k++)
	{
		//选择第二路DMA控制器
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x90) = 1;

#ifdef DMA_INT_MODE
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x00) |= 1<<31|1<<30;
#else
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x00) |= 1<<31;
#endif

		// 设置数据块源地址
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x08) = SDRAM_SRC_ADDR;

		// 设置数据块目的地址
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x0c) = SDRAM_DST_ADDR;

		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR + 0x04) = 0;
#ifdef DMA_CPU_TEST_MEMCPY_HALFWORD
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR + 0x04) |=  (1 << 28);
#endif
#ifdef DMA_CPU_TEST_MEMCPY_WORD
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR + 0x04) |=  (2 << 28);
#endif

		// 设置数据块长度,启动DMA传输

#ifdef DMA_INT_MODE
		times[loop] = gxos_get_rtc_time_ms();
#else
		times[k] = gxos_get_rtc_time_ms();
#endif

		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x04) |= (0xFFFFFFF & copy_bytes);

#ifndef DMA_INT_MODE
		while (!(*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x00) & (1 << 31)))
			;
		*(volatile unsigned int*)(DMA_HIGHT_BASE_ADDR+0x00) |= (1<<31);
#endif

#ifdef DMA_CPU_TOGETHER
#ifdef DMA_CPU_TEST_MEMCPY_WORD
		times2[k] = gxos_get_rtc_time_ms();

		memcpy_word((void *)MEM_SDRAM_DST_ADDR, (void *)MEM_SDRAM_SRC_ADDR, (copy_bytes >> 2));

		times2[k] = gxos_get_rtc_time_ms() - times2[k];
#elif defined(DMA_CPU_TEST_MEMCPY_HALF_WORD)
		times2[k] = gxos_get_rtc_time_ms();

		memcpy_half_word((void *)MEM_SDRAM_DST_ADDR, (void *)MEM_SDRAM_SRC_ADDR, (copy_bytes >> 1));

		times2[k] = gxos_get_rtc_time_ms() - times2[k];
#else /* byte mode */
		times2[k] = gxos_get_rtc_time_ms();

		for(i = 0;i<(copy_bytes >> 2);i++)
			memcpy_byte((void *)MEM_SDRAM_DST_ADDR, (void *)MEM_SDRAM_SRC_ADDR, 4);

		times2[k] = gxos_get_rtc_time_ms() - times2[k];
#endif
#endif

#ifdef DMA_INT_MODE
		while (!flag); /* wait for INT */
		flag = 0;
#else
		times[k] = gxos_get_rtc_time_ms() - times[k];
#endif
	}


	/*	--- SUMMARY --- */
	copy_avgtime = times[0];
	copy_mintime = times[0];
	copy_maxtime = times[0];
#ifdef DMA_CPU_TOGETHER
	copy_avgtime2 = times2[0];
	copy_mintime2 = times2[0];
	copy_maxtime2 = times2[0];
#endif

	for (k=1; k<NTIMES; k++)
	{
		copy_avgtime += times[k];
		copy_mintime = MIN(copy_mintime, times[k]);
		copy_maxtime = MAX(copy_maxtime, times[k]);
#ifdef DMA_CPU_TOGETHER
		copy_avgtime2 += times2[k];
		copy_mintime2 = MIN(copy_mintime2, times2[k]);
		copy_maxtime2 = MAX(copy_maxtime2, times2[k]);
#endif
	}

	/* data compare */
	printf("checking data transfer....\n");
	src_addr = (unsigned long *)SDRAM_SRC_ADDR;
	dst_addr = (unsigned long *)SDRAM_DST_ADDR;
	for(i = 0; i<(copy_bytes >> 2);i++)
	{
		if(*src_addr != *dst_addr)
		{
			printf("***********************************data error*** %d\n",i);
			isError = 1;
			break;
		}
		dst_addr++;
		src_addr++;
	}
	if (isError)
		printf("data transfer FAILED!\n");
	else
		printf("data transfer SUCCESSED!\n");

	copy_avgtime  /= (unsigned long)NTIMES;
#ifdef DMA_CPU_TOGETHER
	copy_avgtime2 /= (unsigned long)NTIMES;
#endif

	printf(HLINE);
	printf("Function      Rate (MB/s)   Avg time(ms)     Min time(ms)     Max time(ms)\n");
	printf("DMA:          %lu               %lu             %lu             %lu\n",
			(((unsigned long)((copy_bytes/MByte) * 1000))/(copy_avgtime)), copy_avgtime,
			copy_mintime, copy_maxtime);
#ifdef DMA_CPU_TOGETHER
	printf("CPU:          %lu        %lu        %lu        %lu\n",
			(((unsigned long)((copy_bytes/MByte) * 1000))/(copy_avgtime2)), copy_avgtime2,
			copy_mintime2, copy_maxtime2);
#endif


#ifdef DMA_INT_MODE
	gx_free_irq(GX_DMA_IRQ);
#endif
	printf(HLINE"\n\n");

	return 0;
}


