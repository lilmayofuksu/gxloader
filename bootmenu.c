#include "stdio.h"
#include "string.h"

#include "config.h"
#include "bootmenu.h"
#include "io.h"
#include "gxhwlib_registers.h"
#include "boot.h"
#include "romfs.h"
#include "commands.h"
#include "partition.h"
#include "flash.h"
#include "common/net/net.h"
#include "bootconfig.h"
#include "driver/serial.h"
#include "rtc.h"
#include "gxota.h"
#include "fat.h"
#include "usb.h"

extern int network_up(int force);

#define FLASH_UNLOCK_FAILED(line) (gxflash_write_protect_unlock() != 0 ? \
	(printf("unlock error in file: %s func: %s line: %d\n", __FILE__, __func__, line), 1) : 0)

#ifdef CONFIG_ENABLE_FULLFUNCTION
extern char show_prompt;
static const char *flashw_msg = "Specify address and data to be written\n";
#endif

COMMAND(boot, command_boot, "<partition name | flash address> -- boots kernel");
void command_boot(int argc, const char **argv)
{
	int ret = -1;
	const char *partition_name = PARTITION_KERNEL;
	struct partition_info *partition;

	if (argc > 1)
		partition_name = argv[1];
	partition = partition_get(partition_name);
	if (partition == NULL)
		printf("error: no partition %s\n", partition_name);
	else
		doboot_kernel(partition);

	if (ret != 0)
	{
		printf("Unknown boot method: %s.\n", argv[1]);
#ifdef CONFIG_ENABLE_OTA
		printf("will enter ota to update\n");
		gxota_entry();
#endif
	}
}

#ifdef CONFIG_ENABLE_NET
COMMAND(bootp, command_bootp, "<server ip address> <file name> [load addr] - load memory and jump");
void command_bootp(int argc, const char **argv)
{
	in_addr_t ipaddr;
	unsigned int load_addr = LOAD_KERNEL_ADDR;
	char string_ip[20];

	if (network_up(0) != 0)
		;
	else if (argv[1] == NULL)
		printf("Specify IP address\n");
	else if (argv[2] == NULL)
		printf("Specify filename to download\n");
	else {
		if(argv[3] != NULL)
			load_addr = atoi(argv[3]);;
		memcpy(string_ip, argv[1], strlen(argv[1]) + 1);
		if (parse_ipaddr((char *)argv[1], &ipaddr) != 0 || !ipv4_ipaddr_valid(ipaddr))
			printf("Invalid IP address\n");
		else {
			unsigned int len;

			if ((ipv4_tftp(ipaddr, g_bootconfig.tftp_port, (char *)argv[2], load_addr, &len)) == 0) {
				printf("tftp finished, %s: 0x%x 0x%x\n", string_ip, len, load_addr);
			}

			run_kernel(load_addr);
		}
	}

}
#endif

#if defined(CONFIG_ENABLE_FULLFUNCTION) && defined(CONFIG_ENABLE_NET)
COMMAND(config, command_config, "<conf> [options] - configures boot loader.");
void command_config(int argc, const char **argv)
{
	static int s_baudrate = CONFIG_UART_BAUDRATE;

	if (argc == 1) {
		return;
	}

	if (strcmp(argv[1], "tftpport") == 0) {
		g_bootconfig.tftp_port = atoi(argv[2]);
	}else if (strcmp(argv[1], "ip") == 0) {
		in_addr_t ipaddr;
		if (parse_ipaddr((char *)argv[2], &ipaddr) == 0 ) {
			g_bootconfig.ipaddr = ipaddr;
		}
	}else if (strcmp(argv[1], "serial") == 0) {
		static int s_validbaudrate[] = {
			9600, 19200, 38400, 57600, 115200, 230400, 0
		};

		int i, baudrate = CONFIG_UART_BAUDRATE;

		if (argv[2] == NULL)
			printf("Setup UART as default baud rate %d\n", baudrate);
		else {
			if (strcmp(argv[2], "fast") == 0)
				baudrate = 115200;
			else if (strncmp(argv[2], "def", 3) == 0)
				baudrate = 38400;
			else
				baudrate = atoi(argv[2]);

			for (i = 0; s_validbaudrate[i] != 0; ++i)
				if (s_validbaudrate[i] == baudrate)
					break;

			if (s_validbaudrate[i] == 0) {
				printf("Invalid baud rate %d\n", baudrate);
				baudrate = 0;
			} else
				printf("Setup UART baud rate: %d\n", baudrate);
		}

		if (baudrate) {
			s_baudrate = baudrate;
			uart_init_port(baudrate);
		}
	} else
		printf("Unknown configuration\n");
}
#endif

/******************************************** Partition Command ********************************************/
COMMAND(partition, command_partition, "<partition name> <server ip> <filename> -- show flash partition list");
void command_partition(int argc, const char **argv)
{
	if (strcmp(argv[1], "show") == 0)
		partition_printf();
}

#ifdef CONFIG_ENABLE_FULLFUNCTION
SUBCOMMAND(partition, erase, command_partition_erase, "<partition name> -- ...", 0);
void command_partition_erase(int argc, const char **argv)
{
	if (argc >= 3) {
		struct partition_info *p;
		p = partition_get(argv[2]);
		if (p) {
			partition_erase(p);
			//partition_save();
		}
	}
}

static void flash_download(const char **argv, const char *buf, unsigned int len)
{
	struct partition_info *p = partition_get(argv[0]);
	gxflash_write_protect_unlock();
	if (p != NULL) {
		if (len > p->total_size)
			printf("out the partition size.\n");
		else {
			printf("Erase partition '%s' ...\n", argv[0]);
			partition_erase(p);
			printf("Write to partition '%s' ...\n", argv[0]);
			partition_write(p, 0, (unsigned char *)buf, len);
		}
	}
	else if (argv[0][0] >= '0' && argv[0][0] <= '9') {
		int flash_addr = atoi(argv[0]);
		int flash_len = (len + 0x10000 - 1) / 0x10000 * 0x10000;
		if((flash_addr + len) > gxflash_getsize()){
			printf("error:flash_addr + download_size > flash_size, please confirm this error.\n");
			return;
		}
		printf("Erase flash address: 0x%x, len: %d\n", flash_addr, flash_len);
		gxflash_erasedata(flash_addr, flash_len);
		printf("Write to flash address: 0x%x, len: %d\n", flash_addr, flash_len);
		gxflash_pageprogram(flash_addr, (uint8_t*)buf, len);
	}
	else
		printf("Error flash address or partition name.\n");
}

static void flash_dump(const char **argv, const char *buf, unsigned int len)
{
	struct partition_info *p = partition_get(argv[0]);
	if (p != NULL) {
		if (len > p->total_size)
			printf("out the partition size.\n");
		else {
			printf("Write from partition '%s' ...\n", argv[0]);
			partition_read(p, 0, (unsigned char *)buf, len);
		}
	}
	else if (argv[0][0] >= '0' && argv[0][0] <= '9') {
		int flash_addr = atoi(argv[0]);
		if((flash_addr + len) > gxflash_getsize()){
			printf("error:flash_addr + download_size > flash_size, please confirm this error.\n");
			return;
		}
		printf("Write from flash address: 0x%x, len: %d\n", flash_addr, len);
		gxflash_readdata(flash_addr, (uint8_t*)buf, len);
	}
	else
		printf("Error flash address or partition name.\n");
}

/******************************************** Serialdown Command ********************************************/
COMMAND(serialdown, command_serialdown, "<partition name|flash addr> <download size> -- download according seial. \
if you use boot tool, boot command: serialdown <partition name|flash addr> <file name>");
void command_serialdown(int argc, const char **argv)
{
	//boot command: serialdown <flash addr> <file name> [file offset] [file len]
	unsigned int len, i;
	char *buf, *tmp;
	
	if(argc < 3){
		printf("arg not enough, please read help.\n");
		return;
	}
	len 		= atoi(argv[2]);

	buf = malloc(len);

	// send "~sta~"
	uart_putc('~');
	uart_putc('s');
	uart_putc('t');
	uart_putc('a');
	uart_putc('~');

	// rev data
	for(i = 0, tmp = buf; i < len; i++)
		*tmp++ = uart_getc();

	// send "~fin~"
	uart_putc('~');
	uart_putc('f');
	uart_putc('i');
	uart_putc('n');
	uart_putc('~');

	flash_download(&argv[1], buf, len);

	free(buf);
}
COMMAND(serialdump, command_serialdump, "<partition name|flash addr> <dump size> -- download according seial. \
if you use boot tool, boot command: serialdump <partition name|flash addr> <length> <file name>");
void command_serialdump(int argc, const char **argv)
{
	//boot command: serialdown <flash addr> <file name> [file offset] [file len]
	unsigned int len, i;
	char *buf, *tmp;
	
	if(argc < 3){
		printf("arg not enough, please read help.\n");
		return;
	}
	len 		= atoi(argv[2]);

	buf = malloc(len);
	flash_dump(&argv[1], buf, len);

	// send "~sta~"
	uart_putc('~');
	uart_putc('s');
	uart_putc('t');
	uart_putc('a');
	uart_putc('~');

	// rev data
	for(i = 0, tmp = buf; i < len; i++)
		uart_putc(*tmp++);

	// send "~fin~"
	uart_putc('~');
	uart_putc('f');
	uart_putc('i');
	uart_putc('n');
	uart_putc('~');

	free(buf);
}

/******************************************** gdbdown Command ********************************************/
COMMAND(gdbdown, command_gdbdown, "<partition name|flash addr> <download size> [memory addr] -- download according jtag.");
void command_gdbdown(int argc, const char **argv)
{
	unsigned int len;
	char *buf;
	
	if(argc < 3){
		printf("arg not enough, please read help.\n");
		return;
	}
	
	if(argc == 4)
		buf = (char*)atoi(argv[3]);
	else
		buf = (char *)DRAMBASE;

	len = atoi(argv[2]);

	flash_download(&argv[1], buf, len);

	free(buf);
}

#ifdef CONFIG_ENABLE_NET
SUBCOMMAND(partition, download, command_partition_download, \
		"<partition name|flash addr> <server ipaddr> <filename> -- download image and write to partition", 0);
void command_partition_download(int argc, const char **argv)
{
	if (network_up(0) != 0)
		;
	else if (argv[2] == NULL)
		printf("Specify Partition name\n");
	else if (argv[3] == NULL)
		printf("Specify IP address\n");
	else if (argv[4] == NULL)
		printf("Specify filename to download\n");
	else {
		in_addr_t ipaddr;

		if (parse_ipaddr((char *)argv[3], &ipaddr) != 0 || !ipv4_ipaddr_valid(ipaddr))
			printf("Invalid IP address\n");
		else {
			unsigned int addr = DRAMBASE;
			unsigned int len;

			while(1){
				if(icmp_ping(ipaddr, 1) > 0)
					break;
				printf("ping failed, please check the network hardware connection");
				printf(" and restart the board to try again.\n");
				net_dev_down();
				net_dev_up();
			}

			if ((ipv4_tftp(ipaddr, g_bootconfig.tftp_port, (char *)argv[4], addr, &len)) == 0) {
				printf("tftp finished %s. address: 0x%x,len: %d\n", argv[4], addr, len);
				flash_download(&argv[2], (char *)addr, len);
			}
		}
	}
}
#endif
#endif

struct info_list_struct {
	char *name;
	unsigned int addr;
};

void command_info_showlist(struct info_list_struct *list)
{
	int i;
	unsigned int data;

	for (i = 0; list[i].name != NULL; ++i) {
		data = __raw_readl(list[i].addr);
		printf("%08x : %s = %08x\n", list[i].addr, list[i].name, data);
	}
}

void show_gpio_status(unsigned int gpio_addr)
{
	int i;
	unsigned int data, mask;

	__raw_writel(0xffffffff, gpio_addr + GPIO_DIR_CFG);
	data = __raw_readl(gpio_addr + GPIO_OUTPUT_VALUE);

	for (i = 0, mask = 1; i < 32; ++i, mask <<= 1)
		printf("GPIO0 %d : %d\n", i, (data & mask) ? 1 : 0);
}

COMMAND(info, command_info, "<class> - shows information on specified class");
void command_info(int argc, const char **argv)
{
	static struct info_list_struct s_irq_info_list[] = {
		{"IRQ_STATUS"          , REG_INTC_BASE + INTC_irq_STATUS},
		{"IRQ_PENDSTAT"        , REG_INTC_BASE + INTC_irq_PENDSTATUS},
		{"IRQ_ENABLESET"       , REG_INTC_BASE + INTC_irq_ENSET},
		{"IRQ_STATUS_HI"       , REG_INTC_BASE + INTC_irq_STATUS_HI},
		{"IRQ_PENDSTAT_HI"     , REG_INTC_BASE + INTC_irq_PENDSTATUS_HI},
		{"IRQ_ENABLESET_HI"    , REG_INTC_BASE + INTC_irq_ENSET_HI},
		{NULL, 0},
	};

	static struct info_list_struct s_fiq_info_list[] = {
		{"FIQ_STATUS"          , REG_INTC_BASE + INTC_fiq_STATUS},
		{"FIQ_PENDSTAT"        , REG_INTC_BASE + INTC_fiq_PENDSTATUS},
		{"FIQ_ENABLESET"       , REG_INTC_BASE + INTC_fiq_ENSET},
		{"FIQ_STATUS_HI"       , REG_INTC_BASE + INTC_fiq_STATUS_HI},
		{"FIQ_PENDSTAT_HI"     , REG_INTC_BASE + INTC_fiq_PENDSTATUS_HI},
		{"FIQ_ENABLESET_HI"    , REG_INTC_BASE + INTC_fiq_ENSET_HI},
		{NULL, 0},
	};

#ifdef CONFIG_ENABLE_SFLASH
	static struct info_list_struct s_sflash_info_list[] = {
		{"SFLA_SPI_CTRL"       , REG_BASE_SPIFLASH + SFLA_SPI_CR},
		{"SFLA_SPI_STATUS"     , REG_BASE_SPIFLASH + SFLA_SPI_SR},
		{NULL, 0},
	};
#endif

	static struct info_list_struct s_dram_info_list[] = {
		{"DRAM_TIMING_CFG"     , REG_BASE_DRAM + TIMING_CONFIG},
		{"DRAM_DRAM_CFG"       , REG_BASE_DRAM + DRAM_CONFIG},
		{"DRAM_PAD_CFG"        , REG_BASE_DRAM + PAD_CONFIG},
		{NULL, 0},
	};

	if (argc == 1) {
		printf("info parameters not enough. please type info <class>.\n");
		return;
	}

	if (strcmp(argv[1], "irq") == 0) {
		command_info_showlist(s_irq_info_list);
	} else if (strcmp(argv[1], "fiq") == 0) {
		command_info_showlist(s_fiq_info_list);
#ifdef CONFIG_ENABLE_SFLASH
	} else if (strcmp(argv[1], "sflash") == 0) {
		command_info_showlist(s_sflash_info_list);
#endif
	} else if (strcmp(argv[1], "dram") == 0) {
		command_info_showlist(s_dram_info_list);
	} else if (strcmp(argv[1], "gpio") == 0) {
		unsigned int addr;
		for (addr = REG_BASE_GPIO1; addr <= REG_BASE_GPIO3; addr += 0x1000)
			show_gpio_status(addr);
	} else{
		printf("info %s not support.\n", argv[1]);
	}

}

/******************************************** Memrory Command ********************************************/
#if defined(CONFIG_ENABLE_FULLFUNCTION) && defined(CONFIG_ENABLE_MEMORY)
COMMAND(mem, command_mem, "<op> [args] - reads from or writes to memory");
void command_mem(int argc, const char **argv)
{
	int read, len;
	unsigned int addr, data = 0;
	extern unsigned long dram_size;

	if (argc == 1)
		return;
	if (strncmp(argv[1], "find", 4) == 0) {
		unsigned int from = DRAMBASE;
		unsigned int to = DRAMBASE + dram_size;

		unsigned int data;
		uint8_t data8 = 0, *ptr8, *ptr8_to;
		uint16_t data16 = 0, *ptr16, *ptr16_to;
		uint32_t data32 = 0, *ptr32, *ptr32_to;

		switch (argv[1][4]) {
			case 'b':
				len = 1;
				break;
			case 'w':
				len = 2;
				break;
			case 'l':
				len = 4;
				break;
			default:
				len = -1;
				break;
		}

		if (len < 0) {
			printf("Invalid data type\n");
			return;
		}

		if (argv[2] == NULL) {
			printf("Specify value to find\n");
			return;
		}
		else {
			data = atoi(argv[2]);
			data <<= (32 - (len * 8));
			data >>= (32 - (len * 8));
		}

		if (argv[3])
			from = atoi(argv[3]);
		if (argv[4])
			to = atoi(argv[4]);

		printf("Searching value 0x%x between 0x%08x-0x%08x\n", data, from, to);

		switch (len) {
			case 1:
				data8 = data;
				ptr8 = (uint8_t *) from;
				ptr8_to = (uint8_t *) to;

				while (ptr8 < ptr8_to) {
					if (*ptr8 == data8) {
						printf("Found value 0x%02x @ 0x%08x\n", data, (unsigned int)ptr8);
						return;
					}
					++ptr8;
				}
				break;
			case 2:
				data16 = data;
				ptr16 = (uint16_t *) from;
				ptr16_to = (uint16_t *) to;

				while (ptr16 < ptr16_to) {
					if (*ptr16 == data16) {
						printf("Found value 0x%04x @ 0x%08x\n", data, (unsigned int)ptr16);
						return;
					}
					++ptr16;
				}
				break;
			case 4:
				data32 = data;
				ptr32 = (uint32_t *) from;
				ptr32_to = (uint32_t *) to;

				while (ptr32 < ptr32_to) {
					if (*ptr32 == data32) {
						printf("Found value 0x%08x @ 0x%08x\n", data, (unsigned int)ptr32);
						return;
					}
					++ptr32;
				}
				break;
		}

		printf("Not found\n");

		return;
	}
	else if (strcmp(argv[1], "clear") == 0) {
		return;
	}

	if ((argv[1][0] == 's') && (argv[1][1] == 'u') && (argv[1][2] == 'm')) {
		unsigned int size, sum;
		if (argc != 4) {
			printf("Specify addr and size\n");
			return;
		}

		addr = atoi(argv[2]);
		size = atoi(argv[3]);
		sum = binfile_crc_check((void *)addr, size);
		printf("Sum is 0x%08x\n", sum);
		return;
	}

	switch (argv[1][0]) {
		case 'r':
			read = 0;
			break;
		case 'w':
			read = 1;
			break;
		default:
			read = -1;
			break;
	}

	switch (argv[1][1]) {
		case 'b':
			len = 1;
			break;
		case 'w':
			len = 2;
			break;
		case 'l':
			len = 4;
			break;
		default:
			len = -1;
			break;
	}

	if (read == -1 || len == -1 || argv[1][2] != 0) {
		printf("Invalid operation\n");
		return;
	}

	if (argc == 2) {
		printf("Specify address\n");
		return;
	}

	addr = atoi(argv[2]);

	if (read == 0) {
		switch (len) {
			case 1:
				data = __raw_readb(addr);
				break;
			case 2:
				data = __raw_readw(addr);
				break;
			case 4:
				data = __raw_readl(addr);
				break;
		}

		printf("Read %d : Addr = %08x, Data = %0*x (%d)\n", len, addr, len * 2, data, data);
	}
	else {
		if (argc == 3) {
			printf("Specify data\n");
			return;
		}

		data = atoi(argv[3]);

		switch (len) {
			case 1:
				__raw_writeb(data, addr);
				break;
			case 2:
				__raw_writew(data, addr);
				break;
			case 4:
				__raw_writel(data, addr);
				break;
		}

		printf("Write %d : Addr = %08x, Data = %0*x (%d)\n", len, addr, len * 2, data, data);
	}
}

COMMAND(memtest, command_memtest, "run the linux memtest code");
void command_memtest(int argc, const char **argv)
{
	extern void memory_test(void);
	memory_test();
}

COMMAND(memcmp, command_memcmp, "<addr1> <addr2> [len] - compares memory region");
void command_memcmp(int argc, const char **argv)
{
	unsigned int i, addr1, addr2, len = 0x100;
	unsigned char *ptr1, *ptr2;
	unsigned int ndiff = 0, firstdiff = 0;

	if (argc == 1) {
		return;
	}

	if (argc < 3) {
		printf("Specify addresses to compare\n");
		return;
	}

	addr1 = atoi(argv[1]);
	addr2 = atoi(argv[2]);
	if (argc >= 4)
		len = atoi(argv[3]);

	ptr1 = (unsigned char *)addr1;
	ptr2 = (unsigned char *)addr2;

	for (i = 0; i < len; ++i) {
		if (ptr1[i] != ptr2[i]) {
			if (ndiff++ == 0)
				firstdiff = i;
		}
	}

	if (ndiff == 0)
		printf("No difference\n");
	else {
		printf("Found %d differences\n", ndiff);
		printf("First diff. @ %08x : %02x %02x\n", firstdiff, ptr1[firstdiff], ptr2[firstdiff]);
	}
}

COMMAND(memcpy, command_memcpy, "<to> <from> [len] - copies memory region");
void command_memcpy(int argc, const char **argv)
{
	unsigned int to, from, len = 0x100;

	if (argc == 1) {
		return;
	}

	if (argc < 3) {
		printf("Specify addresses to copy\n");
		return;
	}

	to = atoi(argv[1]);
	from = atoi(argv[2]);
	if (argc >= 4)
		len = atoi(argv[3]);

	memcpy((void *)to, (void *)from, len);

	printf("Copy completed\n");
}
#endif

/******************************************** Flash Command ********************************************/
COMMAND(flash, command_flash, "<command> [args...] - flash operation");
void command_flash(int argc, const char **argv)
{
	char *cmd;

	if(argv[1] == NULL){
		printf("flash command insufficient parameters. please type 'flash help'.\n");
		goto gxflash_out;
	}

	cmd = (char *)argv[1];

	if (strcmp(argv[1], "probe") == 0) {
		gxflash_init();
	}

	else if (strcmp(argv[1], "forcelist") == 0) {
		goto gxflash_out;
	}
#ifdef CONFIG_ENABLE_FLASH_TEST
	else if (strcmp(argv[1], "comtest") == 0) {
		flash_complete_test();
	}
#endif

#ifdef CONFIG_ENABLE_FULLFUNCTION
	else if (strcmp(argv[1], "lock") == 0) {
		unsigned int addr;

		if (argv[2] == NULL)
			goto gxflash_out;

		addr = atoi(argv[2]);
		gxflash_write_protect_lock(addr);
	}
	else if (strcmp(argv[1], "unlock") == 0) {
		FLASH_UNLOCK_FAILED(1304);
	}
	else if (strcmp(argv[1], "badinfo") == 0) {
		gxflash_badinfo();
	}
	else if (!strcmp(argv[1], "readb")) {
		unsigned int addr;
		unsigned char indata;

		if (argc < 3) {
			printf(flashw_msg);
			goto gxflash_out;
		}

		addr = atoi(argv[2]);

		gxflash_readdata(addr, &indata, 1);
		printf("%08x : %02x => \n", addr, indata);
	}
	else if (!strcmp(argv[1], "test")) {
		gxflash_test((int)(argc - 2),(char**)( argv + 2));
		while(1);
	}
#endif
	else
		printf("Unknown command\n");

gxflash_out:
	;
}

SUBCOMMAND(flash, switch, flash_switch_cmd, "<type> : type 0:spinor 1:spinand 2:normal nand", 0);
void flash_switch_cmd(int argc, const char **argv)
{
	if(argc == 3)
		flash_switch_type(atoi(argv[2]));
	else
		printf("error: parameters error.\n");
}

#ifdef CONFIG_ENABLE_FULLFUNCTION
SUBCOMMAND(flash, writeb, flash_writeb, "<addr> <data> : writes one byte of data into specified address", 0);
void flash_writeb(int argc, const char **argv)
{
	unsigned int addr;
	unsigned char data, indata;

	if (argc < 4) {
		printf(flashw_msg);
		return;
	}

	addr = atoi(argv[2]);
	data = (unsigned char)atoi(argv[3]);

	gxflash_readdata(addr, &indata, 1);
	printf("%08x : %02x => ", addr, indata);
	if (FLASH_UNLOCK_FAILED(1364))
		return;
	gxflash_pageprogram(addr, &data, 1);
	gxflash_readdata(addr, &indata, 1);
	printf("%02x\n", indata);
}

SUBCOMMAND(flash, read, flash_read, "<flash addr> <memory addr> <length> -- read data from flash to memory", 0);
void flash_read(int argc, const char **argv)
{
	unsigned int ramaddr, flashaddr, len;

	if (argc < 5) {
		printf(flashw_msg);
		return;
	}

	flashaddr = atoi(argv[2]);
	ramaddr = atoi(argv[3]);
	len = atoi(argv[4]);

	gxflash_readdata(flashaddr, (unsigned char *)ramaddr, len);
}

SUBCOMMAND(flash, write, flash_write, "<flash addr> <memory addr> <length> -- writes block of data into specified address", 0);
void flash_write(int argc, const char **argv)
{
	unsigned int to, from, len;

	if (argc < 5) {
		printf(flashw_msg);
		return;
	}

	to = atoi(argv[2]);
	from = atoi(argv[3]);
	len = atoi(argv[4]);

	printf("Writing... ");
	if (FLASH_UNLOCK_FAILED(1405))
		return;
	gxflash_pageprogram(to, (unsigned char *)from, len);
	printf("done\n");
}

SUBCOMMAND(flash, eraseall, flash_eraseall, " -- erases all serial flash memory", 0);
void flash_eraseall(int argc, const char **argv)
{
	char str[128];

	if (show_prompt == '1') {
		printf("This will erase entire serial flash. Are you sure? (y/N) ?");
		gets(str, sizeof str, 0);
		if (str[0] == 'Y' || str[0] == 'y')
		{
			printf("Erasing... ");
			gxflash_chiperase();
			printf("done\n");
		}
	}
	else {
		printf("Erasing... ");
		gxflash_chiperase();
		printf("done\n");
	}
}

SUBCOMMAND(flash, erase, flash_erase, "<addr> <length> -- erases one or more sectors of serial flash memory", 0);
void flash_erase(int argc, const char **argv)
{
	char str[128];
	unsigned int addr, start, end, len = 1;

	if (argv[2] == NULL) {
		printf("Specify address and length to erase\n");
		return;
	}

	addr = atoi(argv[2]);
	if (argc > 3)
		len = atoi(argv[3]);

	gxflash_calcblockrange(addr, len, &start, &end);

	if (show_prompt == '1') {
		printf("This will erase 0x%08x - 0x%08x. Are you sure? (y/N) ", start, end);
		gets(str, sizeof str, 0);
		if (str[0] == 'Y' || str[0] == 'y') {
			printf("Erasing... ");
			gxflash_erasedata(addr, len);
			printf("done\n");
		}
	}
	else {
		printf("Erasing... ");
		gxflash_erasedata(addr, len);
		printf("done\n");
	}
}
#endif

/******************************************** Network command ********************************************/
#ifdef CONFIG_ENABLE_NET
int network_up(int force)
{
	int state;

	if ((state = net_found()) == NETDEV_NODEV) {
		printf("Network device is not exist\n");
		return 1;
	} else if (state == NETDEV_UP && !force) {
		return 0;
	}

	if (g_bootconfig.protocol == BOOTNET_NONE) {
		printf("Configure network setting first\n");
		return 2;
	} else if (net_dev_up() == 0) {
		printf("Networking is enabled\n");
		return 0;
	} else {
		printf("Networking failure\n");
		return 3;
	}
}

COMMAND(net, command_net, "<command> [args...] - net operation");
void command_net(int argc, const char **argv)
{
	if (argc == 1) {
		return;
	}

	if (!net_found()) {
		printf("Network device is not exist\n");
		return;
	}

	if (strcmp(argv[1], "up") == 0) {
		network_up(1);
	} else if (strcmp(argv[1], "down") == 0) {
		net_dev_down();
		printf("Networking is disabled\n");

#if 0
	} else if (strcmp(argv[1], "bootp") == 0) {
		ipv4_bootp(1);
	} else if (strcmp(argv[1], "dhcp") == 0) {
		ipv4_bootp(0);
#endif
	} else if (strcmp(argv[1], "status") == 0) {
		net_device_status();
	}
#ifdef CONFIG_ENABLE_NETWORK_DNS
	else if (strcmp(argv[1], "dns") == 0) {
		if (argv[2] == NULL)
			printf("Specify host name\n");
		else {
			in_addr_t ipaddr;
			ipaddr = ipv4_gethostbyname(argv[2]);
			printf("IP address of %s is ", argv[2]);
			if (ipv4_ipaddr_valid(ipaddr))
				printf("%s\n", ipaddr_to_str(ipaddr));
			else
				printf("Invalid\n");
		}
	}
#endif
}

SUBCOMMAND(net, configip, net_configip, "<ipaddr> -- network stb ipaddr configuration", 0);
void net_configip(int argc, const char **argv)
{
	in_addr_t ipaddr;
	if(argc < 3)
	{
		printf("parameters not enough.\n");
		return;
	}
	if (parse_ipaddr((char *)argv[2], &ipaddr) == 0 )
		g_bootconfig.ipaddr = ipaddr;
}

SUBCOMMAND(net, configport, net_configport, "<tftpport> -- network tftpport configuration", 0);
void net_configport(int argc, const char **argv)
{
	if(argc < 3)
	{
		printf("parameters not enough.\n");
		return;
	}
	g_bootconfig.tftp_port = atoi(argv[2]);
}

SUBCOMMAND(net, configshow, net_configshow, "-- shows current network configuration", 0);
void net_configshow(int argc, const char **argv)
{
	int stat, valid;

	printf("Current network configuration\n");
	stat = net_found();
	printf("  Status : %s\n",
			(stat == NETDEV_NODEV) ? "No device" :
			((stat == NETDEV_DOWN) ? "Down" : "Up"));

	if (stat != NETDEV_NODEV) {
		valid = ipv4_ipaddr_valid(g_bootconfig.ipaddr);
		printf("  IP Address : %s\n",
				valid ? ipaddr_to_str(g_bootconfig.ipaddr) : "Not assigned");
		if (valid) {
			printf("  Netmask    : %s\n", ipaddr_to_str(g_bootconfig.netmask));
			printf("  Gateway    : %s\n", ipaddr_to_str(g_bootconfig.gateway));
			printf("  Server     : %s\n", ipaddr_to_str(g_bootconfig.server));
			printf("  DNS Server : %s\n", ipaddr_to_str(g_bootconfig.dns));
			printf("  Domain     : %s\n", g_bootconfig.domain);
			printf("  TFTP Port  : %d\n", g_bootconfig.tftp_port);
		}
	}
}

SUBCOMMAND(net, arp, net_arp, "<ip address>", 0);
void net_arp(int argc, const char **argv)
{
	in_addr_t ipaddr;

	if (network_up(0) != 0)
		;
	else if (argv[2] == NULL) {
		arp_listtable(NULL);
	} else {
		if (parse_ipaddr((char *)argv[2], &ipaddr) != 0 || !ipv4_ipaddr_valid(ipaddr))
			printf("Invalid IP address\n");
		else {
			arptable_t *arp = arp_dorequest(ipaddr, 0);

			if (arp)
				arp_listtable(arp);
		}
	}
}

SUBCOMMAND(net, ping, net_ping, "<ip address>", 0);
void net_ping(int argc, const char **argv)
{
	in_addr_t ipaddr;

	if (network_up(0) != 0)
		;
	else if (argv[2] == NULL)
		printf("Specify IP address\n");
	else {
		if (parse_ipaddr((char *)argv[2], &ipaddr) != 0 || !ipv4_ipaddr_valid(ipaddr))
			printf("Invalid IP address\n");
		else {
			if(icmp_ping(ipaddr, 1) <= 0)
				printf("network ping is error.\n");
			else
				printf("network ping is ok.\n");
		}
	}
}

SUBCOMMAND(net, tftp, net_tftp, "<ip address> <filename>", 0);
void net_tftp(int argc, const char **argv)
{
	in_addr_t ipaddr;
	char string_ip[20];

	if (network_up(0) != 0)
		;
	else if (argv[2] == NULL)
		printf("Specify IP address\n");
	else if (argv[3] == NULL)
		printf("Specify filename to download\n");
	else {
		memcpy(string_ip, argv[2], strlen(argv[2]) + 1);
		if (parse_ipaddr((char *)argv[2], &ipaddr) != 0 || !ipv4_ipaddr_valid(ipaddr))
			printf("Invalid IP address\n");
		else {
			unsigned int addr = DRAMBASE;
			unsigned int len;

			if ((ipv4_tftp(ipaddr, g_bootconfig.tftp_port, (char *)argv[3], addr, &len)) == 0) {
				printf("tftp finished, %s: 0x%x 0x%x\n", string_ip, len, addr);
			}
		}
	}
}

#endif

#ifdef CONFIG_ENABLE_USB
extern int au_usb_stor_curr_dev;
int usb_cmd_init(void)
{
	block_dev_desc_t *stor_dev;
	int res = 0;

	if(au_usb_stor_curr_dev == -1){
		/* start USB */
		if (usb_stop() < 0) {
			printf("usb_stop failed\n");
			return -1;
		}
		if (usb_init() < 0) {
			printf("usb_init failed\n");
			return -1;
		}
		/*
		 * check whether a storage device is attached (assume that it's
		 * a USB memory stick, since nothing else should be attached).
		 */
		au_usb_stor_curr_dev = usb_stor_scan(0);
		if (au_usb_stor_curr_dev == -1) {
			printf("No device found. Not initialized?\n");
			res = -1;
			goto xit;
		}
		/* check whether it has a partition table */
		stor_dev = usb_stor_get_dev(0);
		if (stor_dev == NULL) {
			printf("uknown device type\n");
			res = -1;
			goto xit;
		}

		if (fat_register_device(stor_dev, 1) != 0) {
			printf("Unable to use USB %d:%d for fatls\n",
				au_usb_stor_curr_dev, 1);
			res = -1;
			goto xit;
		}

		if (file_fat_detectfs() != 0) {
			printf("file_fat_detectfs failed\n");
		}
	}
 xit:
	return res;	
}

COMMAND(usbdown, command_usb, "<partition name|flash addr> <download size> <file name> -- download according usb. ");
void command_usb(int argc, const char **argv)
{
	int ret = -1;
	char *pbuf = NULL;
	unsigned int download_size = 0;

	if (argc < 4) {
		printf("error: parameters not enough.\n");
		return;
	}
	
	usb_cmd_init();

	download_size = atoi(argv[2]);
	pbuf = malloc(download_size);
	if (pbuf == NULL) {
		printf("error: malloc failed.\n");
		goto exit;
	}

	if ((ret = file_fat_read(argv[3], pbuf, download_size)) == -1) {
		printf("error: file fat read return -1, error.\n");
		goto exit;
	} else
		printf("actually read file(%s) length 0x%x.\n", argv[3], ret);

	flash_download(&argv[1], pbuf, download_size);

exit:
	if(pbuf)
		free(pbuf);
	return;
}
#endif

///////////////////// COMMAND INIT LIST //////////////////////////////
struct bootldr_command *command_list[] = {
	CMD(partition),
	CMD(boot),
#if defined(CONFIG_ENABLE_FULLFUNCTION) && defined(CONFIG_ENABLE_NET)
	CMD(config),
#endif
	CMD(flash),

#if defined(CONFIG_ENABLE_FULLFUNCTION) && defined(CONFIG_ENABLE_MEMORY)
	CMD(mem),
	CMD(memtest),	
	CMD(memcmp),
	CMD(memcpy),
#ifdef CONFIG_ENABLE_NET
	CMD(net),
#endif
#ifdef CONFIG_ENABLE_USB
	CMD(usb),
#endif
#endif
	NULL,
};

void command_init(void)
{
	int i = 0;
	while (command_list[i++]);
}
