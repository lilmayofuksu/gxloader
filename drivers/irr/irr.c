#include "stdio.h"
#include "string.h"

#include "irr.h"
#include "gx_api.h"
#include "gxhwlib_registers.h"

#if 0
#define IRR_DBG(...)                printf( __VA_ARGS__)
#else
#define IRR_DBG(...)
#endif

#define IRR_KFIFO_SIZE (8)

enum
{
    ISR_HANDLED  = 1,               /*  Interrupt was handled             */
    ISR_CALL_DSR = 2                /*  Schedule DSR                      */
};

// Functions in this module
int irr_read(void *buffer, uint32 *len);
int irr_ioctl(uint32 key,void *buf);
unsigned char  irr_init(void);
int irr_lookup(void);
int irr_close(void);

static gx_irr_extra irr_extra = {
    .irr_isrpri = 10,                 //int pri
    .irr_mode = O_NONBLOCK,           //mode
};

static int irr_parse_default(gx_irr_extra*  extra)
{
    return 0;
}

static int irr_parse_nec(gx_irr_extra*  extra)
{
    uint32 i, sig_time, mark_time;
    uint32 num = extra->pulse_num;

    mark_time = (extra->pulse_val[0] & 0xFFFF);

    if (((num > IRR_MAX_SIMCODE_PULSE_NUM) &&
                (num < IRR_MAX_FULLCODE_PULSE_NUM)) ||
            (num > IRR_MAX_FULLCODE_PULSE_NUM)||(num == 0)) {
        IRR_DBG("<warn>Receive interfere code.\n");
        return -1;
    }

    if ((mark_time < (3*IRR_PROTCOL_TIME))||(mark_time > (9*IRR_PROTCOL_TIME))) {
        IRR_DBG("<warn>Receive interfere code.\n");
        return -1;
    }

    /* deal with simcode */
    if (num <= IRR_MAX_SIMCODE_PULSE_NUM) {
        extra->counter_simple++;
        IRR_DBG("counter_simple:%d\n", extra->counter_simple);

        if (extra->counter_simple <= 5) {
            return -1;
        } else {
            return 0;
        }
    } else {
        extra->counter_simple = 0;
    }

    /* decode */
    extra->key_code = 0;
    for (i = 1; i < IRR_MAX_FULLCODE_PULSE_NUM; i++) {
        mark_time = (extra->pulse_val[i] & 0xFFFF);
        sig_time  = (extra->pulse_val[i] >> 16);

        IRR_DBG("line(%d) mark_time[%d]:0x%x sig_time[%d]:0x%x\n",
                __LINE__, i, mark_time, i, sig_time);
        extra->key_code <<= 1;

        if((sig_time) < (IRR_AVERAGE_PULSE_WIDTH)) {
            extra->key_code |= 1;
        }
    }

    return 0;
}

static int irr_parse_philips(gx_irr_extra*  extra)
{
    uint32 i, sig_time, mark_time;
    uint32 num = extra->pulse_num;

    mark_time = (extra->pulse_val[0] & 0xFFFF);

    if ((num < IRR_RC5_MIN_PULSE_NUM) || (num > IRR_RC5_MAX_PULSE_NUM)||
            (mark_time < IRR_RC5_PROTCOL_TIME) || (mark_time > (IRR_RC5_PROTCOL_TIME*3))) {
        IRR_DBG("<warn>Receive interfere code.\n");
        return -1;
    }

    /* decode */
    extra->key_code = 0;
    uint32 key_bit = 1;
    for (i = 0; i < num; i++) {
        mark_time = (extra->pulse_val[i] & 0xFFFF);
        sig_time  = (extra->pulse_val[i] >> 16);

        IRR_DBG("line(%d) mark_time[%d]:0x%x sig_time[%d]:0x%x\n",
                __LINE__, i, mark_time, i, sig_time);

        if ((2* mark_time) > (IRR_RC5_PROTCOL_TIME*3)) {
            //toggle bit
            key_bit ^= 1;
            sig_time -= IRR_RC5_PROTCOL_TIME;
        }

        extra->key_code <<= 1;
        extra->key_code |= key_bit;

        if ((2*sig_time) > (IRR_RC5_PROTCOL_TIME*5)) {
            extra->key_code <<= 1;
            //toggle bit
            key_bit ^= 1;
            extra->key_code |= key_bit;
        }
    }

    if ((extra->key_code & 0x1000) == 0) {
        IRR_DBG("<warn>Receive interfere code.\n");
        return -1;
    }
    extra->key_code &= 0x7FF; //get last 11bits

    return 0;
}

static int irr_parse_dvb_40bit(gx_irr_extra*  extra)
{
    uint32 mark_time;
    uint32 sig_time;
    uint32 index;
    uint32 key_code = 0;

    //32 bit key code
    key_code = 0;
    for (index = 16; index >8; index--)
    {
        mark_time = (extra->pulse_val[index] & 0xFFFF);
        sig_time  = (extra->pulse_val[index] >> 16);

        key_code <<= 1;
        if(sig_time > (IRR_AVERAGE_PULSE_WIDTH_STB40))
        {
            key_code |= 1;
        }
    }

    for (index = 24; index >16; index--)
    {
        mark_time = (extra->pulse_val[index] & 0xFFFF);
        sig_time  = (extra->pulse_val[index] >> 16);

        key_code <<= 1;
        if(sig_time > (IRR_AVERAGE_PULSE_WIDTH_STB40))
        {
            key_code |= 1;
        }
    }

    for (index = 33; index >25; index--)
    {
        mark_time = (extra->pulse_val[index] & 0xFFFF);
        sig_time  = (extra->pulse_val[index] >> 16);

        key_code <<= 1;
        if(sig_time > (IRR_AVERAGE_PULSE_WIDTH_STB40))
        {
            key_code |= 1;
        }
    }

    for (index = 41; index >33; index--)
    {
        mark_time = (extra->pulse_val[index] & 0xFFFF);
        sig_time  = (extra->pulse_val[index] >> 16);

        key_code <<= 1;
        if(sig_time > (IRR_AVERAGE_PULSE_WIDTH_STB40))
        {
            key_code |= 1;
        }
    }

    extra->key_code = key_code;
    return 0;
}

static int irr_parse_bescon(gx_irr_extra*  extra)
{
    uint32 mark_time;
    uint32 sig_time;
    uint32 index;
    uint32 key_code = 0;

    uint64 bit_str;
    uint32 sig_sub_mark;
    uint32 pulse_index;

    //D16-D14 :3Î»Òýµ¼Âë
    //D13    :ÆæÅ¼Ð£ÑéÎ»£¬ÓÃÀ´ÅÐ¶ÏÊÇ·ñÊÇ¼òÂë£¬ÈçÈ¡·´ÔòÎªÈ«Âë£¬·´Ö®Îª¼òÂë
    //D12-D8 :5Î»ÏµÍ³Âë£¬ºãÎª0
    //D7 -D0 :8Î»¼üÂë
    key_code = 0;
    bit_str = 0;
    pulse_index = 0;
    index = 0;

    //²»´¦ÀíµÚ1¸öÒýµ¼Âë
    for(pulse_index = 1; pulse_index < extra->pulse_num; pulse_index++)
    {
        mark_time = (extra->pulse_val[pulse_index] & 0xFFFF);
        sig_time = (extra->pulse_val[pulse_index] >> 16);

        sig_sub_mark = sig_time - mark_time;

        if(2*mark_time > 3*IRR_PROTCOL_TIME_BESCON)
        {
            bit_str |= (1 << index);
            index++;
            bit_str |= (1 << index);
            index++;
        }
        else
        {
            bit_str |= (1 << index);
            index++;
        }

        if(2*sig_sub_mark > 3*IRR_PROTCOL_TIME_BESCON)
        {
            index += 2;
        }
        else
        {
            index++;
        }
    }

    //ÒòGXÐ¾Æ¬½ØÈ¡ºìÍâÂö³åµÄÌØÕ÷£¬¿ÉÄÜ»áÃ»¼ÇÂ¼µ½×îºóµÄÒ»Ð©Î»µÄÊý¾Ý
    //ÐèÒª½øÐÐÐÞÕý
    if((2*IRR_MAX_PULSE_NUM_BESCON) - index == 1)
    {
        bit_str |= (1 << (index));
    }
    else if((2*IRR_MAX_PULSE_NUM_BESCON) - index == 2)
    {
        bit_str |= (1 << (index));
    }
    else if((2*IRR_MAX_PULSE_NUM_BESCON) - index == 3)
    {
        bit_str |= (1 << (index));
        bit_str |= (1 << (index + 1));
    }

    //¼ÆËãkey_code
    for(index = 0;index < (2*IRR_MAX_PULSE_NUM_BESCON);index += 2)
    {
        key_code <<= 1;
        if(0x00 == (uint8)((bit_str >> index) & 0x01)
                &&0x01 == (uint8)((bit_str >> (index+1)) & 0x01))
        {
            key_code |= 1;
        }
        else if(0x01 == (uint8)((bit_str >> index) & 0x01)
                &&0x00 == (uint8)((bit_str >> (index+1)) & 0x01))
        {
            continue;
        }
        else
        {
            key_code = 0xFFFFFFFF;
            break;
        }
    }

    extra->key_code = key_code;
    return 0;
}

static int irr_parse_panasonic(gx_irr_extra*  extra)
{
    uint32 i, sig_time, mark_time;
    uint8 data0 = 0, data1 = 0;

    // 16 bit key code
    data0 = 0;
    for (i = 33; i < 41; i++)
    {
        mark_time = (extra->pulse_val[i] & 0xFFFF);
        sig_time  = (extra->pulse_val[i] >> 16);

        if(sig_time > (IRR_PROTCOL_TIME_PANASONIC * 3))
        {
            data0 |= (1<<(i-33));
        }
    }

    data1 = 0;
    for (i = 41; i < 49; i++)
    {
        mark_time = (extra->pulse_val[i] & 0xFFFF);
        sig_time  = (extra->pulse_val[i] >> 16);

        if(sig_time > (IRR_PROTCOL_TIME_PANASONIC * 3))
        {
            data1 |= (1<<(i-41));
        }
    }
    extra->key_code = (data0 <<24)|(data1<<8);

    return 0;
}

struct irr_algorithm gx_irr_algorithm =
{
    .functionality = irr_parse_default,
};

int irr_read(void *buffer, uint32 *len)
{
    uint32 *data = buffer;
    uint32 size = *len;
    gx_irr_extra *extra = &irr_extra;


retry:
    if (kfifo_len(extra->queue) == 0)
    {
        if((extra->irr_mode & O_NONBLOCK) == O_NONBLOCK)
        {
            return -1;
        }
        goto retry;
    }
    else
    {
        if (extra->algo->functionality == irr_parse_panasonic)
            mdelay(150);

        kfifo_get(extra->queue, (unsigned char *)data, sizeof(uint32));
        if (*data == 0)
        {
            return -1;
        }

        size--;
    }

    *len -= size;

    IRR_DBG("read_fifo key_code:0x%x\n",*(unsigned int *)data);

    return 0;
}

int irr_ioctl(uint32 key, void *buf)
{
    gx_irr_extra *extra = &irr_extra;
    switch (key)
    {
        case IRR_NONBLOCK:
            extra->irr_mode = O_NONBLOCK;
            break;
        default:
            break;
    }
    return 0;
}

int irr_close(void)
{
    gx_irr_extra *extra = &irr_extra;

    IRR_MODULE_DIS(extra);
    return 0;
}

static int irr_protocol_detect( gx_irr_extra*  extra)
{
    uint32 pulse_num = extra->pulse_num;
    uint32 mark_time = 0;

    //¸ù¾ÝÂö³åµÄÊýÄ¿×ÔÊÊÓ¦²»Í¬µÄ±ê×¼
    if((IRR_MIN_PULSE_NUM_PHILIPS <= pulse_num
                && IRR_MAX_PULSE_NUM_PHILIPS >= pulse_num)
            || (IRR_MIN_PULSE_NUM_BESCON <= pulse_num
                && IRR_MAX_PULSE_NUM_BESCON >= pulse_num))
    {
        mark_time = (extra->pulse_val[0] & 0xFFFF);
        //besconµÄÆðÊ¼Î»¸ßµçÆ½ºãÎª420us
        if (2 * mark_time < IRR_PROTCOL_TIME_BESCON * 3
                && (2 * mark_time > IRR_PROTCOL_TIME_BESCON * 1))
        {
            //bescon±ê×¼
            extra->algo->functionality = irr_parse_bescon;
        }
        else
        {
            //philips±ê×¼
            extra->algo->functionality = irr_parse_philips;
        }
    }
    else if(IRR_MAX_SIMCODE_PULSE_NUM >= pulse_num
            || IRR_MAX_FULLCODE_PULSE_NUM <= pulse_num)
    {
        if(pulse_num >=49)
        {
            //ËÉÏÂ±ê×¼
            extra->algo->functionality = irr_parse_panasonic;
        }
        else if(pulse_num >=42)
        {
            extra->algo->functionality = irr_parse_dvb_40bit;
        }
        else if(pulse_num>=33)
        {
            //NEC±ê×¼
            extra->algo->functionality = irr_parse_nec;
        }
        else if(pulse_num <= IRR_MAX_SIMCODE_PULSE_NUM)
        {
            ;
        }
        else
        {
            //protocol not suported
            return -1;
        }
    }
    else
    {
        return -1;
    }
    return 0;
}

static void irr_get_fifo_data(gx_irr_extra*  extra)
{
    uint32 i;

    extra->pulse_num = (uint32)IRR_LEVEL_NUM_STATUS(extra);
    IRR_DBG("Receive data num:%d\n", extra->pulse_num);

    if(extra->pulse_num > IRR_MAX_PULSE_NUM )
    	extra->pulse_num = IRR_MAX_PULSE_NUM;

    for(i = 0; i < extra->pulse_num; i++)
        extra->pulse_val[i] = (uint32)rIRR_FIFO(extra);
}

//void irr_interrupt_dsr(int vector, (void *) data)
int irr_interrupt_isr(int vector, void* pdata)
{
    gx_irr_extra*  extra   = & irr_extra;

    gx_mask_irq(vector); //mask irr irq

    irr_get_fifo_data(extra);

    IRR_INT_TIMEOUT_CLR(extra);
    IRR_MODULE_DIS(extra);

    if (irr_protocol_detect(extra) < 0)
        goto exit;

    if (extra->algo->functionality(extra) < 0)
        goto exit;

    IRR_DBG("key_code:0x%x\n", extra->key_code);
    kfifo_put(extra->queue, (unsigned char *)&extra->key_code, sizeof(uint32));


exit:
    gx_unmask_irq(vector);
    IRR_MODULE_EN(extra);

    return 0;
}

void irr_poll(void)
{
    gx_irr_extra*  extra   = & irr_extra;

    irr_get_fifo_data(extra);

    IRR_INT_TIMEOUT_CLR(extra);
    IRR_MODULE_DIS(extra);

    if (irr_protocol_detect(extra) < 0)
        goto exit;

    if (extra->algo->functionality(extra) < 0)
        goto exit;

    IRR_DBG("key_code:0x%x\n", extra->key_code);
    kfifo_put(extra->queue, (unsigned char *)&extra->key_code, sizeof(uint32));


exit:
    IRR_MODULE_EN(extra);
}

unsigned char irr_init(void)
{
    gx_irr_extra *extra = &irr_extra;
    uint32 sys_clk = 0, irr_clk = 0;

    extra->irr_base = REG_BASE_IRR;
    extra->irr_isrvec = 4;          //irr source number
    sys_clk = GX_EXT_CLOCK ;
    irr_clk = CONFIG_SYS_HZ;

    rIRR_CNTL(extra) = (CNTL_TOV | CNTL_FIFOIL | CNTL_ENIR | CNTL_FIFOTM);
    IRR_DIV_SET(extra, sys_clk, irr_clk);     //set irr clock

    extra->algo = &gx_irr_algorithm;

    extra->queue = kfifo_alloc(IRR_KFIFO_SIZE);

    gx_request_irq(extra->irr_isrvec, irr_interrupt_isr, NULL);

    IRR_INT_TIMEOUT_CLR(extra);

    return 0;
}

