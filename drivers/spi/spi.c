#include "config.h"
#include "spi.h"
#include "io.h" 

//
// Primitive functions
//

void spi_sendcommand(unsigned int cmd)
{
	spi_set_transfer_byte(0);
	__raw_writeb(cmd, REG_BASE_SPIFLASH + SFLA_SPI_TX_DATA);
}

unsigned char inline sflash_readb(void)
{
	__raw_writeb(0, REG_BASE_SPIFLASH + SFLA_SPI_TX_DATA);	        // send stuff bits and get
	spi_start_work();
	return __raw_readb(REG_BASE_SPIFLASH + SFLA_SPI_RX_DATA);	// read result
}

void inline sflash_writeb(unsigned int data)
{
	__raw_writeb(data, REG_BASE_SPIFLASH + SFLA_SPI_TX_DATA);
}

unsigned short inline sflash_readw(void)
{
	return __raw_readw(REG_BASE_SPIFLASH + SFLA_SPI_RX_DATA);	// read result
}

void inline sflash_writew(unsigned int data)
{
	__raw_writew(data, REG_BASE_SPIFLASH + SFLA_SPI_TX_DATA);
}

unsigned int inline sflash_readl(void)
{
	return __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_RX_DATA);	// read result
}

void sflash_writel(unsigned int data)
{
	//do not delete this sentence due to pageprogram operation delay etc
	spi_set_transfer_byte(3);
	__raw_writel(data, REG_BASE_SPIFLASH + SFLA_SPI_TX_DATA);
}

void spi_set_transfer_byte(int byte_num)
{
	unsigned int spi_ctrl = 0;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl &= (~SPI_TRANS_NUM);
	spi_ctrl |= (byte_num << BIT_SPI_TRANS_NUM);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
}

void spi_csoutput_enable(enum spi_csoutput_en csoutput_en, enum spi_csoutput_mode csoutput_mode)
{
	unsigned int spi_ctrl = 0;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl |= (1 << BIT_SPI_CS_FORCE);

	switch (csoutput_mode) 
	{
		case SPI_CS_HIGHT_OUTPUT:
			if (csoutput_en == SPI_CS_OUTPUT_VALID) 
			{
				spi_ctrl |= (1 << BIT_SPI_CS_EN);
				spi_ctrl |= (1 << BIT_SPI_CS_POL);
			}
			else 
			{
				spi_ctrl &= ~(1 << BIT_SPI_CS_EN);
				spi_ctrl &= ~(1 << BIT_SPI_CS_POL);
			}
			break;

		case SPI_CS_LOW_OUTPUT:
			if (csoutput_en == SPI_CS_OUTPUT_VALID)
			{
				spi_ctrl |= (1 << BIT_SPI_CS_EN);
				spi_ctrl &= ~(1 << BIT_SPI_CS_POL);
			}
			else
			{
				spi_ctrl &= ~(1 << BIT_SPI_CS_EN);
				spi_ctrl |= (1 << BIT_SPI_CS_POL);
			}
			break;

		default:
			break;
	}
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
}

void spi_start_work(void)
{
	unsigned int tmp = 0;
	unsigned int spi_ctrl = 0;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl |= (1 << BIT_SPI_GO);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
	
	do {
		tmp = (__raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_SR) & 0x1) ;
	}
	while ( 0 == tmp) ;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl &= ~(1 << BIT_SPI_GO);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
}

void spi_start_work2(void)
{
	unsigned int spi_ctrl;
	
	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl |= (1 << BIT_SPI_GO);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
}

void spi_end_work(void)
{
	unsigned int spi_ctrl;
	unsigned int tmp = 0;
	do {
		tmp = (__raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_SR) & 0x1) ;
	}
	while ( 0 == tmp) ;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl &= ~(1 << BIT_SPI_GO);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);

}

void spi_reset_work(void)
{
	__raw_writel(SFLASH_CONTROL_VALUE, REG_BASE_SPIFLASH + SFLA_SPI_CR);

}

void spi_csoutput_disable(void)
{
	unsigned int spi_ctrl;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl &= ~(1 << BIT_SPI_CS_EN);
	spi_ctrl &= ~(1 << BIT_SPI_CS_FORCE);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
}

//---------------------------use for spinand-----------------------------//

void spi_set_transfer_mode(int mode)
{
	unsigned int spi_ctrl = 0;

	spi_ctrl  = __raw_readl(REG_BASE_SPIFLASH + SFLA_SPI_CR);
	spi_ctrl &= (~SPI_TRANS_NUM);
	spi_ctrl |= (mode << BIT_SPI_TRANS_NUM);
	__raw_writel(spi_ctrl, REG_BASE_SPIFLASH + SFLA_SPI_CR);
}

void spi_sendcmd(const char *buf, int len)
{
	unsigned int data = 0;
	
	if(len <= 0)
		return;

	switch(len){
		case 1:
			spi_set_transfer_mode(0);
			data = *buf;
			break;
		case 2:
			spi_set_transfer_mode(1);
			data = (*buf << 8) | *(buf+1);
			break;
		case 3:
			spi_set_transfer_mode(2);
			data = (*buf << 16) | (*(buf+1) << 8) | *(buf+2);
			break;
		case 4:
			spi_set_transfer_mode(3);
			data = (*buf << 24) | (*(buf+1) << 16) | (*(buf+2) << 8) | *(buf+3);
			break;
		default:
			break;
	}
	__raw_writel(data, REG_BASE_SPIFLASH + SFLA_SPI_TX_DATA);
	spi_start_work();
}

void spi_senddata(const char *buf, int len)
{
	int i;
	uint32_t write_data;
	uint8_t *ptr = (uint8_t *)buf;

	spi_set_transfer_mode(3);
	for(i = 0; i < (len / 4); i++)
	{
		write_data = (*ptr++)<<24;
		write_data |= (*ptr++)<<16;
		write_data |= (*ptr++)<<8;
		write_data |= (*ptr++);
		sflash_writel(write_data);
		spi_start_work();
	}

	spi_set_transfer_byte(0);
	for(i = 0; i < (len % 4); i++)
	{
		write_data = *ptr++;
		sflash_writeb(write_data);
		spi_start_work();
	}

	return;
}

void spi_recvdata(const char *buf, int len)
{
	uint32_t i, data;
	int word_len, tmp_len;
	uint8_t *ptr = (uint8_t *)buf;

	if(len <= 0)
		return;

	spi_set_transfer_mode(3);

	word_len = (len >> 2);
	word_len <<= 2;
	tmp_len = len & 3;

	for (i = 0; i < word_len; i += 4)
	{
		spi_start_work();
		data = sflash_readl();
		*ptr++ = (data >> 24) & 0xff;
		*ptr++ = (data >> 16) & 0xff;
		*ptr++ = (data >> 8) & 0xff;
		*ptr++ = data & 0xff;
	}

	if (tmp_len)
	{
		spi_start_work();
		data = sflash_readl();

		for(i = 0; i < tmp_len; i++)
		{
			*ptr++ = ((data >> 24) & 0xff);
			data   = data << 8;
		}
	}
}

