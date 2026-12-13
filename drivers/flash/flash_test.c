#include "stdio.h"
#include "io.h"
#include "util.h"
#include "config.h"
#include "gx_api.h"
#include "gxhwlib_registers.h"
#include "flash.h"
#include "string.h"

#ifdef CONFIG_ENABLE_FLASH_TEST
sflash_db_t sflash_test_db = {.param = 0};//DUAL_READ};
int sflash_test_single(uint32_t addr, uint32_t len)
{
	uint8_t *p, *p2, *p_src, *p_dst, *p_tmp;
	int i;
	//uint32_t block_size = 1024*64;
	//uint32_t block_num = 0;
	p = malloc(len);
	if(p == NULL)
	{
		printf("LINE%d:malloc failed.malloc len=0x%x\n", __LINE__, len);
		while(1);
	}	
	//sflash_gx_readl(&sflash_test_db, addr, p, len);
	gxflash_readdata(addr, p, len);
	printf("sflash_gx_readl finish.\n");
	/*for(i = 0, p_tmp = p; i < len; i++)
	{
		printf("0x%x ", *p_tmp++);
	}
	printf("\nprintf finish.\n");*/
	free(p);
	/*block_num = ((addr+len-1)/block_size + 1) - addr/block_size;
	for(i = 0; i < block_num; i++)
	{
		sflash_gx_sectorerase(&sflash_test_db, addr + block_size*i);
	}*/
	gxflash_erasedata(addr, len);
	printf("sflash erase finish.\n");

	p = malloc(len);
	if(p == NULL)
	{
		printf("LINE%d:malloc failed.malloc len=0x%x\n", __LINE__, len);
		while(1);
	}	
	//sflash_gx_readl(&sflash_test_db, addr, p, len);
	printf("read addr=0x%x, len=%d\n", addr, len);
	gxflash_readdata(addr, p, len);
	printf("sflash_gx_readl finish.\n");
	for(i = 0, p_tmp = p; i < len; i++)
	{
		//printf("0x%x ", *p_tmp++);
		if(*p_tmp++ != 0xff)	/*确认擦除后数据是否为全1*/
		{
			printf("erase error, i = %d\n", i);
			//break;
			while(1);		//擦除错误则停止，便于打印观看
		}
	}
	/*printf("\nprintf finish.\n");*/
	free(p);

	
	p2 = malloc(len);
	if(p2 == NULL)
	{
		printf("LINE%d:malloc failed.malloc len=0x%x\n", __LINE__, len);
		while(1);
	}		
	memcpy(p2, (uint8_t*)DRAMBASE, len);
	//sflash_gx_pageprogram(&sflash_test_db, addr, p2, len);
	gxflash_pageprogram(addr, p2, len);
	printf("sflash page program finish.\n");
	p = malloc(len);
	if(p == NULL)
	{
		printf("LINE%d:malloc failed.malloc len=0x%x\n", __LINE__, len);
		while(1);
	}		
	//sflash_gx_readl(&sflash_test_db, addr, p, len);
	gxflash_readdata(addr, p, len);
	printf("sflash_gx_readl finish.\n");
	/*for(i = 0, p_tmp = p; i < len; i++)
	{
		printf("0x%x ", *p_tmp++);
	}
	printf("\nprintf finish.\n");*/
	p_src = p;
	p_dst = p2;
	for(i = 0; i < len; i++)
	{
		if((*p_src++) != (*p_dst++))
		{
			printf("cmp error. i = %d. read=0x%x, orig=0x%x\n", i, *(p_src-1), *(p_dst-1));
			free(p);		
			free(p2);
			return -1;
		}
	}
	printf("cmp finish. src equal dst.\n");
	free(p);		
	free(p2);	
	return 0;
}

typedef struct sflash_test_struct_s{
	uint32_t 	addr;
	uint32_t 	len;
}sflash_test_struct_t;
sflash_test_struct_t sflash_test_array[] = {
	{0x14000, 112350}, {0x15000, 112350}, {0x15000, 131072}, {0x1a0c0, 112350}, {0x1a000, 112352}, {0x1a0c0, 112352}, \
	{0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {0, 7}, /*测试少数字节的读写*/	\
	{1, 1}, {1, 2}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {1, 7}, {1, 8}, {1, 9}, {1, 10}, /*测试未对齐的读写*/	\
	{0, 100}, {0, 256}, {0, 512}, /*测试稍多字节的读写*/	\
	{100, 256}, {100,100}, {200, 100}, {300, 300}, {100, 500}, /*测试跨PAGE读写*/	\
	{0, 0x1000}, {0, 0x1000+1}, {0, 0x1000+2}, {0, 0x1000+3}, {0, 0x1000+4}, /*测试多字节读写*/	\
	{0, 0x100000}, {0, 0x200000}, {0, 0x400000} /*测试M级别字节读写*/		\
	/*此外还将产生随机地址和随机大小进行测试*/
};
sflash_test_struct_t nandflash_test_array[] = {
	{0x1000, 0x1000}, {0x0, 0x10000}, {0x10000, 0x10000}, {0x80000, 0x10000}, \
	{0x100000, 0x100000}, {0x60000, 0x800000}, {0x60000, 0x10000}, \
	{0x50000, 0x10000}, {0x30000, 0x10000}, {0x20000, 0x30000}
};

#define RAND_TEST_ADDR_MAX     0x100000
#define RAND_TEST_LEN_MAX      0x100000
static uint64_t holdrand_test = 1;
#define RAND_TEST_RANDMAX      0x7fff
uint32_t rand_test(void)
{
	return (((holdrand_test = holdrand_test * 214013L + 2531011L) >> 16 ) & 0x7fff);
}
void flash_complete_test(void)
{
	sflash_test_struct_t *p_array;
	int i, num;
	switch(flash_get_type()){
		case 0:		//spi nor
			num = sizeof(sflash_test_array) / sizeof(sflash_test_struct_t);
			p_array = sflash_test_array;
			break;
		case 1:		//spi nand
		case 2:		//nand
			num = sizeof(nandflash_test_array) / sizeof(sflash_test_struct_t);
			p_array = nandflash_test_array;
			break;
		default:
			printf("error: cann't find flash type.\n");
			return;
	}
	gxflash_write_protect_unlock();
	*(volatile unsigned int*)DRAMBASE= 0x04030201;
	for(i = 0; i < num; i++)
	{
		printf(">>>>>sflash_test:addr=0x%x, len = %d\n", \
			p_array[i].addr, p_array[i].len);
		if(sflash_test_single(p_array[i].addr, p_array[i].len))
		{	
			printf("*****sflash_test_failed:addr=0x%x, len = %d\n\n\n", \
				p_array[i].addr, p_array[i].len);
			//continue;
			while(1);
		}
		printf(">>>>>sflash_test_success.\n\n\n");
	}
	while(1)	/*随机数测试*/
	{
		uint32_t addr_tmp, len_tmp;
		addr_tmp = (RAND_TEST_ADDR_MAX * rand_test()/(0x7fff+1) );
		len_tmp = (RAND_TEST_LEN_MAX * rand_test()/(0x7fff+1) );

		switch(flash_get_type()){
			case 0:
				break;
			case 1:
			case 2:
				addr_tmp = addr_tmp / 2048 * 2048;
				len_tmp = addr_tmp / 2048 * 2048;
				break;
			default:
				break;
		}

		printf(">>>>>sflash_test:addr=0x%x, len = %d\n", addr_tmp, len_tmp);
		if(sflash_test_single(addr_tmp, len_tmp))
		{	
			printf("*****sflash_test_failed:addr=0x%x, len = %d\n\n\n", \
				addr_tmp, len_tmp);
			//continue;
			while(1);
		}
		printf(">>>>>sflash_test_success.\n\n\n");
	}
	printf("flash comtest finished.\n");
	while(1);
}
#endif

