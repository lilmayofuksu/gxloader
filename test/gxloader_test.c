/*
 * =====================================================================================
 *
 *       Filename:  gxloader_test.c
 *
 *    Description:  
 *
 *       Compiler:  gcc
 *
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *
 * =====================================================================================
 */
#ifndef NULL
#define NULL 0
#endif
extern int entry(unsigned int ddr_size);

static void gxtest_irr_isr(void)
{
    unsigned int ret = 1;
    unsigned int len = 4;
    unsigned char *buffer = malloc(4);

    do{
        ret = irr_read(buffer, &len);
    }while(ret);

    printf("buffer = %x\r\n",*(unsigned int*)buffer);
}

int main(int argc, char** argv)
{

    gxate_entry();
    printf("irr_test start, please press keyboard\r\n");
    do
    {
        gxtest_irr_isr();
    }while(1);

    return 0;
}

