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
#include "load_kernel.h"

extern int network_up(int force);
extern void wdt_reboot(unsigned int ms);
extern unsigned long long gx_timer_get_us(void);
extern unsigned int gx_timer_get_ms(void);
extern void gx_timer_delay_us(unsigned int us);
extern int gx_timer_init(void);
extern int gx_otp_read(unsigned int addr, unsigned int len, unsigned char *buf);
extern int gx_otp_write(unsigned int addr, unsigned int len, unsigned char *buf);
extern unsigned char *hexstr_to_bin(const char *str, int *len);
extern unsigned long long simple_strtoull(const char *cp, char **endp, unsigned int base);
extern void doboot(int argc, const char **argv);
extern void print_part_dos(block_dev_desc_t *dev_desc);

#define FLASH_UNLOCK_OR_RETURN(line) \
	if (gxflash_write_protect_unlock() != 0) { \
		printf("unlock error in file: %s func: %s line: %d\n", __FILE__, __func__, line); \
		return; \
	}
#ifdef CONFIG_ENABLE_FULLFUNCTION
static const char *flashw_msg = "Specify address and data to be written\n";
#endif

static unsigned int swap32(unsigned int x)
{
	return (x << 24) | (x >> 24) | ((x & 0xff00) << 8) | ((x & 0xff0000) >> 8);
}

static unsigned int checksum(unsigned int sum, const unsigned char *buf, int len)
{
	unsigned char key[4] = {0x12, 0x34, 0x56, 0x78};
	int i;

	for (i = 0; i < len; i++)
		sum += key[i % 4] ^ buf[i];

	return sum;
}

COMMAND(cmdline, command_cmdline, "<operate> -- operate 'show' to show cmdline.");
void command_cmdline(int argc, const char **argv)
{
	if (strcmp(argv[1], "show") == 0)
		printf("cmdline:%s\n", CONFIG_CMDLINE_VALUE);
	else
		printf("ex. type 'cmdline show' to show cmdline.\n");
}

COMMAND(md, command_md, "<hexaddr> [count] -- memory display, 32-bit words");
void command_md(int argc, const char **argv)
{
	unsigned int addr, i, n = 1;
	if (argc < 2) {
		printf("usage: md <hexaddr> [count]\n");
		return;
	}
	addr = (unsigned int)simple_strtoull(argv[1], NULL, 16) & ~3u;
	if (argc >= 3)
		n = (unsigned int)simple_strtoull(argv[2], NULL, 16);
	for (i = 0; i < n; i++) {
		if ((i & 3) == 0)
			printf("\n%08x:", addr + i * 4);
		printf(" %08x", *(volatile unsigned int *)(addr + i * 4));
	}
	printf("\n");
}

COMMAND(mw, command_mw, "<hexaddr> <hexval> -- memory write, 32-bit word");
void command_mw(int argc, const char **argv)
{
	unsigned int addr, val;
	if (argc < 3) {
		printf("usage: mw <hexaddr> <hexval>\n");
		return;
	}
	addr = (unsigned int)simple_strtoull(argv[1], NULL, 16) & ~3u;
	val = (unsigned int)simple_strtoull(argv[2], NULL, 16);
	*(volatile unsigned int *)addr = val;
	printf("wrote [%08x] = %08x\n", addr, val);
}

COMMAND(time, command_time, "<get_us | get_ms > <delay ms> -- get system run time or test delay func");
void command_time(int argc, const char **argv)
{
	unsigned int ms, start, end;

	if (argc < 2 || (strcmp(argv[1], "delay") == 0 && argc == 2)) {
		printf("error: less argument\n");
		return;
	}

	ms = atoi(argv[2]);
	gx_timer_init();
	if (strcmp(argv[1], "delay") == 0) {
		start = gx_timer_get_ms();
		gx_timer_delay_us(ms * 1000);
		end = gx_timer_get_ms();
		printf("start delay time : %d ms\n", start);
		printf("end delay time : %d ms\n", end);
	} else if (strcmp(argv[1], "get_us") == 0)
		printf("system run time : %d us\n", (unsigned int)gx_timer_get_us());
	else if (strcmp(argv[1], "get_ms") == 0)
		printf("system run time : %d ms\n", gx_timer_get_ms());
	else
		printf("error: time command error parameters. please type \"time help\"\n");
}

#ifdef CONFIG_ENABLE_RTC
COMMAND(rtctime, command_rtctime, "<read> -- read rtc time");
void command_rtctime(int argc, const char **argv)
{
	RtcDateTime_t t;

	if (strcmp(argv[1], "read") == 0) {
		rtc_time_read(&t);
		printf("Year : %d\n", bcd_to_decimal(t.TmYear));
		printf("Month : %d\n", bcd_to_decimal(t.TmMonth));
		printf("Day : %d\n", bcd_to_decimal(t.TmDay));
		printf("Week : %d\n", bcd_to_decimal(t.TmWeek));
		printf("Hour : %d\n", bcd_to_decimal(t.TmHour));
		printf("Min : %d\n", bcd_to_decimal(t.TmMin));
		printf("Sec : %d\n", bcd_to_decimal(t.TmSec));
		printf("Ms : %d\n", bcd_to_decimal(t.TmMs));
		printf("Us : %d\n", bcd_to_decimal(t.TmUs));
	} else
		printf("rtctime command error parameters. please type \"rtctime help\"\n");
}
#endif

COMMAND(boot, command_boot, "<partition name | flash address> -- boots kernel");
void command_boot(int argc, const char **argv)
{
	doboot(argc, argv);
}

COMMAND(reboot, command_reboot, "[time]  -- reboot after time,time unit is ms and default is 10ms");
void command_reboot(int argc, const char **argv)
{
	if (argc > 2)
		printf("too many parameters, please read help.\n");
	else if (argc == 1)
		wdt_reboot(10);
	else if (argc == 2)
		wdt_reboot(atoi(argv[1]));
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

			if ((ipv4_tftp(ipaddr, g_bootconfig.tftp_port, TFTPOP_RRQ, (char *)argv[2], load_addr, &len)) == 0) {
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
			uart_init_port(baudrate, 0);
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
			FLASH_UNLOCK_OR_RETURN(249)
			partition_erase(p);
		}
	}
}

void flash_dump(const char **argv, char *buf, unsigned int len)
{
	struct partition_info *p = partition_get(argv[0]);
	if (p != NULL) {
		if (len > p->total_size)
			printf("out the partition size.\n");
		else {
			printf("Write from partition '%s' ...\n", argv[0]);
			partition_read(p, 0, buf, len);
		}
	}
	else if (argv[0][0] >= '0' && argv[0][0] <= '9') {
		int flash_addr = atoi(argv[0]);
		if ((flash_addr + len) > gxflash_get_info(3)) {
			printf("error:flash_addr + download_size > flash_size, please confirm this error.\n");
			return;
		}
		printf("Write from flash address: 0x%x, len: %d\n", flash_addr, len);
		gxflash_readdata(flash_addr, (uint8_t*)buf, len);
	}
	else
		printf("Error flash address or partition name.\n");
}

void flash_download(const char **argv, char *buf, unsigned int len, int yaffs)
{
	struct partition_info *p = partition_get(argv[0]);

	FLASH_UNLOCK_OR_RETURN(503)

	if (p != NULL) {
		if (len > p->main_size)
			printf("out the partition size.\n");
		else {
			printf("Erase partition '%s' ...\n", argv[0]);
			partition_erase(p);
			printf("Write to partition '%s' ...\n", argv[0]);
			if (yaffs == 1)
				gxflash_pageprogram_yaffs2(p->start_addr, (uint8_t*)buf, len);
			else
				partition_write(p, 0, buf, len);
		}
	}
	else if (argv[0][0] >= '0' && argv[0][0] <= '9') {
		int flash_addr = atoi(argv[0]);
		if ((flash_addr + len) > gxflash_get_info(3)) {
			printf("error:flash_addr + download_size > flash_size, please confirm this error.\n");
			return;
		}
		if (yaffs == 1) {
			unsigned int erase_len = len / 0x840 * 0x800;
			printf("Erase flash address: 0x%x, len: %d\n", flash_addr, erase_len);
			gxflash_erasedata(flash_addr, erase_len);
			printf("Write to flash address: 0x%x, yaffs len: %d\n", flash_addr, len);
			gxflash_pageprogram_yaffs2(flash_addr, (uint8_t*)buf, len);
		} else {
			printf("Erase flash address: 0x%x, len: %d\n", flash_addr, len);
			gxflash_erasedata(flash_addr, len);
			printf("Write to flash address: 0x%x, len: %d\n", flash_addr, len);
			gxflash_pageprogram(flash_addr, (uint8_t*)buf, len);
		}
	}
	else
		printf("Error flash address or partition name.\n");
}

static void flash_download_wholebin(char *buf)
{
	char *name, *data;
	char addr[12];
	struct partition_table table;
	int i;

	name = malloc(10);
	if (name == NULL) {
		printf("file: %s, line:%d, malloc error!\n", __FILE__, 587);
		return;
	}

	if (partition_search_table((unsigned char *)buf, &table) != 0) {
		printf("Search partition table fail!\n");
		return;
	}
	partition_printf_table(&table);

	for (i = 0; i < table.count; i++) {
		unsigned int start = table.tables[i].start_addr;
		unsigned int size = table.tables[i].total_size;
		int aligned;

		if (start & 0x1ffff) {
			printf("partition addr is not aligned. File: %s, Line: %d\n", __FILE__, 602);
			aligned = 0;
		} else
			aligned = 1;
		if (!aligned)
			return;
		data = buf + start;
		sprintf(addr, "0x%x", start);
		strncpy(name, addr, 10);
		if (table.tables[i].file_system_type == YAFFS2)
			flash_download((const char **)&name, data, size, 1);
		else
			flash_download((const char **)&name, data, size, 0);
	}
}

/******************************************** gdbdown Command ********************************************/
COMMAND(gdbdown, command_gdbdown, "<partition name|flash addr> <download size> [wholebin] [memory addr] -- download according jtag.");
void command_gdbdown(int argc, const char **argv)
{
	unsigned int len;
	char *buf;
	int wholebin;

	if(argc < 3){
		printf("arg not enough, please read help.\n");
		return;
	}

	wholebin = strcmp(argv[3], "wholebin") == 0;
	if (argc == 4 && !wholebin)
		buf = (char *)atoi(argv[3]);
	else if (argc == 5)
		buf = (char *)atoi(argv[4]);
	else
		buf = (char *)DRAMBASE;

	len = atoi(argv[2]);

	if (wholebin == 1 && flash_get_type() != 0)
		flash_download_wholebin(buf);
	else
		flash_download(&argv[1], buf, len, 0);

	free(buf);
}

/******************************************** Serial Command ********************************************/
static void serial_send(const char *buf, int len)
{
	unsigned int crc;
	unsigned char *p;
	int i;

	uart_putc('~', 0);
	uart_putc('s', 0);
	uart_putc('t', 0);
	uart_putc('a', 0);
	uart_putc('~', 0);

	for (i = 0; i < len; i++)
		uart_putc(buf[i], 0);

	crc = checksum(0, (const unsigned char *)buf, len);

	uart_putc('~', 0);
	uart_putc('c', 0);
	uart_putc('r', 0);
	uart_putc('c', 0);
	uart_putc('~', 0);

	crc = swap32(crc);
	p = (unsigned char *)&crc;
	for (i = 0; i < 4; i++)
		uart_putc(p[i], 0);

	uart_putc('~', 0);
	uart_putc('f', 0);
	uart_putc('i', 0);
	uart_putc('n', 0);
	uart_putc('~', 0);
}

static int serial_recv(char *buf, int len)
{
	unsigned int crc, rcv, val;
	unsigned char *p;
	int i;

	uart_putc('~', 0);
	uart_putc('s', 0);
	uart_putc('t', 0);
	uart_putc('a', 0);
	uart_putc('~', 0);

	for (i = 0; i < len; i++)
		buf[i] = uart_getc(0);

	crc = checksum(0, (const unsigned char *)buf, len);

	uart_putc('~', 0);
	uart_putc('c', 0);
	uart_putc('r', 0);
	uart_putc('c', 0);
	uart_putc('~', 0);

	p = (unsigned char *)&rcv;
	for (i = 0; i < 4; i++)
		p[i] = uart_getc(0);

	val = swap32(rcv);
	if (val != crc) {
		printf("err: calc crc(0x%08x) != rcv crc(0x%08x)\n", crc, val);
		return -1;
	}

	uart_putc('~', 0);
	uart_putc('f', 0);
	uart_putc('i', 0);
	uart_putc('n', 0);
	uart_putc('~', 0);

	return 0;
}

COMMAND(serialdump, command_serialdump, "<partition name|flash addr> <dump size> -- download according serial. \
if you use boot tool, boot command: serialdump <partition name|flash addr> <length> <file name>");
void command_serialdump(int argc, const char **argv)
{
	unsigned int len;
	char *buf;

	if(argc < 3){
		printf("arg not enough, please read help.\n");
		return;
	}
	len = atoi(argv[2]);

	buf = malloc(len);
	flash_dump(&argv[1], buf, len);
	serial_send(buf, len);
	free(buf);
}

COMMAND(serialdown, command_serialdown, "<partition name|flash addr> <download size> [yaffs|wholebin]-- download according serial. \
if you use boot tool, boot command: serialdown <partition name|flash addr> <file name>");
void command_serialdown(int argc, const char **argv)
{
	unsigned int len;
	char *buf;

	if(argc < 3){
		printf("arg not enough, please read help.\n");
		return;
	}
	len = atoi(argv[2]);

	buf = malloc(len);
	if (serial_recv(buf, len) != 0)
		return;

	if (strcmp(argv[3], "wholebin") == 0 && flash_get_type() != 0)
		flash_download_wholebin(buf);
	else if (strcmp(argv[3], "yaffs") == 0 || strcmp(argv[3], "yaffs2") == 0)
		flash_download(&argv[1], buf, len, 1);
	else
		flash_download(&argv[1], buf, len, 0);

	free(buf);
}

/******************************************** OTP Command ********************************************/
COMMAND(sflash_otp, command_sflash_otp, "<lock|status|erase|setregion num|getregion> -- get the lock status or region or erase the sflash otp");
void command_sflash_otp(int argc, const char **argv)
{
	const char *cmd;
	unsigned char status;
	unsigned int region;

	if (argc < 2) {
		printf("arg not enough, please read help.\n");
		return;
	}

	cmd = argv[1];
	if (strcmp("lock", cmd) == 0)
		gxflash_otp_lock();
	else if (strcmp("status", cmd) == 0) {
		gxflash_otp_status(&status);
		printf("otp status:%d\n", status);
	} else if (strcmp("erase", cmd) == 0)
		gxflash_otp_erase();
	else if (strcmp("getregion", cmd) == 0) {
		gxflash_otp_get_region(&region);
		printf("otp region:%d\n", region);
	} else if (strcmp("setregion", cmd) == 0) {
		if (gxflash_otp_set_region(atoi(argv[2])) == 0)
			printf("otp region change => [%d] success\n", atoi(argv[2]));
		else
			printf("otp region change fail\n");
	} else
		printf("arg error, please read help.\n");
}

SUBCOMMAND(sflash_otp, write, command_sflash_otp_write, "<otp address> <file name> -- use boot tool write sflash otp", 0);
void command_sflash_otp_write(int argc, const char **argv)
{
	unsigned int addr, len;
	char *buf;

	if (argc < 4) {
		printf("arg not enough, please read help.\n");
		return;
	}

	addr = atoi(argv[2]);
	len = atoi(argv[3]);
	buf = malloc(len);
	if (serial_recv(buf, len) == 0) {
		gxflash_otp_write(addr, (unsigned char *)buf, len);
		free(buf);
	}
}

SUBCOMMAND(sflash_otp, read, command_sflash_otp_read, "<otp address> <len> <file name>-- read data from sflash otp", 0);
void command_sflash_otp_read(int argc, const char **argv)
{
	unsigned int addr, len;
	char *buf;

	if (argc < 4) {
		printf("arg not enough, please read help.\n");
		return;
	}

	addr = atoi(argv[2]);
	len = atoi(argv[3]);
	buf = malloc(len);
	if (buf == NULL)
		return;
	if (gxflash_otp_read(addr, (unsigned char *)buf, len) < 0)
		return;
	serial_send(buf, len);
	free(buf);
}

SUBCOMMAND(gx_otp, write, command_gx_otp_write, "<gx otp address> <file name> --use boot tool write gx otp", 0);
void command_gx_otp_write(int argc, const char **argv)
{
	unsigned int addr, len;
	char *buf;

	if (argc < 4) {
		printf("arg not enough, please read help.\n");
		return;
	}

	addr = atoi(argv[2]);
	len = atoi(argv[3]);
	buf = malloc(len);
	if (serial_recv(buf, len) == 0) {
		gx_otp_write(addr, len, (unsigned char *)buf);
		free(buf);
	}
}

SUBCOMMAND(gx_otp, twrite, command_gx_otp_twrite, "<gx otp address> <hex digits string> --use boot tool write gx otp", 0);
void command_gx_otp_twrite(int argc, const char **argv)
{
	unsigned int addr, crc, rcv_crc;
	unsigned char *data;
	char *str;
	int n, odd, len;

	if (argc < 4) {
		printf("arg not enough, please read help.\n");
		return;
	}

	n = strlen(argv[3]);
	odd = n & 1;
	if (odd) {
		str = malloc(n + 1);
		*str++ = '0';
	} else
		str = malloc(n);
	strcpy(str, argv[3]);
	if (odd)
		str--;

	addr = atoi(argv[2]);
	data = hexstr_to_bin(str, &len);
	if (data == NULL) {
		printf("bad hex digits string, please read help.\n");
		return;
	}

	if (argc == 5) {
		rcv_crc = simple_strtoull(argv[4], NULL, 16);
		crc = checksum(atoi(argv[2]), (const unsigned char *)argv[3], strlen(argv[3]));
		if (crc != rcv_crc) {
			printf("calc string crc(0x%08x) != rcv crc(0x%08x)\n", crc, rcv_crc);
			return;
		}
		printf("check \"%s %s\" crc(0x%x) ok\n", argv[2], argv[3], crc);
	}

	gx_otp_write(addr, len, data);
	free(data);
	free(str);
	printf("write gx otp finish!\n");
}

SUBCOMMAND(gx_otp, read, command_gx_otp_read, "<gx otp address> <length> <file name> --read gx otp", 0);
void command_gx_otp_read(int argc, const char **argv)
{
	unsigned int addr, len;
	char *buf;

	if (argc < 4) {
		printf("arg not enough, please read help.\n");
		return;
	}

	addr = atoi(argv[2]);
	len = atoi(argv[3]);
	buf = malloc(len);
	gx_otp_read(addr, len, (unsigned char *)buf);
	serial_send(buf, len);
	free(buf);
}

SUBCOMMAND(gx_otp, tread, command_gx_otp_tread, "<gx otp address> <length> --read gx otp", 0);
void command_gx_otp_tread(int argc, const char **argv)
{
	unsigned int addr, crc;
	unsigned char *buf;
	int i, len;

	if (argc < 4) {
		printf("arg not enough, please read help.\n");
		return;
	}

	addr = atoi(argv[2]);
	len = atoi(argv[3]);
	buf = malloc(len);
	gx_otp_read(addr, len, buf);
	crc = checksum(addr, buf, len);
	printf("read gx otp data: ");
	for (i = 0; i < len; i++)
		printf("0x%02x ", buf[i]);
	printf("0x%x\n", crc);
	free(buf);
}

#ifdef CONFIG_ENABLE_NET
static unsigned int net_dtb_len;
static char *net_dtb_buf;

COMMAND(netdump, command_netdump, "<partition name|flash addr> <server ipaddr> <file name> <dump size> -- dump according net. ");
void command_netdump(int argc, const char **argv)
{
	unsigned int len;
	in_addr_t ipaddr;
	char *buf;

	if (argc < 5) {
		printf("error: parameters not enough(%d).\n", argc);
		return;
	}

	if (network_up(0) != 0)
		;
	else if (argv[1] == NULL)
		printf("Specify Partition name\n");
	else if (argv[2] == NULL)
		printf("Specify IP address\n");
	else if (argv[3] == NULL)
		printf("Specify filename to dump in\n");
	else if (argv[4] == NULL)
		printf("Specify length\n");
	else if (parse_ipaddr((char *)argv[2], &ipaddr) != 0 || !ipv4_ipaddr_valid(ipaddr))
		printf("Invalid IP address\n");
	else {
		len = atoi(argv[4]);
		buf = malloc(len);
		if (buf == NULL) {
			printf("error: malloc failed.\n");
			return;
		}
		flash_dump(&argv[1], buf, len);

		while (1) {
			if (icmp_ping(ipaddr, 1) > 0)
				break;
			printf("ping failed, please check the network hardware connection");
			printf(" and restart the board to try again.\n");
			net_dev_down();
			net_dev_up();
		}

		if (ipv4_tftp(ipaddr, g_bootconfig.tftp_port, TFTPOP_WRQ, (char *)argv[3], (unsigned int)buf, &len) == 0)
			printf("tftp finished %s. Partition: %s,length: %d\n", argv[3], argv[1], len);

		if (buf != (char *)DRAMBASE)
			free(buf);
	}
}

SUBCOMMAND(partition, download, command_partition_download, \
		"<partition name|flash addr> <server ipaddr> <filename> <file size> <yaffs|null> -- download image and write to partition", 0);
void command_partition_download(int argc, const char **argv)
{
	in_addr_t ipaddr;
	unsigned int len;
	char *buf, *tmp;
	unsigned int size;
	int ret;

	if (network_up(0) != 0)
		;
	else if (argv[2] == NULL)
		printf("Specify Partition name\n");
	else if (argv[3] == NULL)
		printf("Specify IP address\n");
	else if (argv[4] == NULL)
		printf("Specify filename to download\n");
	else if ((ret = parse_ipaddr((char *)argv[3], &ipaddr)) != 0 || !ipv4_ipaddr_valid(ipaddr))
		printf("Invalid IP address\n");
	else {
		len = 0;
		if (argv[5] == NULL) {
			size = 0x3F60000;
			buf = (char *)DRAMBASE;
		} else {
			size = atoi(argv[5]);
			buf = malloc(size);
			if (buf == NULL) {
				printf("%s:%d malloc failed, malloc size=0x%x\n", __func__, 737, atoi(argv[5]));
				return;
			}
		}

		while (1) {
			if (icmp_ping(ipaddr, 1) > 0)
				break;
			printf("ping failed, please check the network hardware connection");
			printf(" and restart the board to try again.\n");
			net_dev_down();
			net_dev_up();
		}

		if (ipv4_tftp(ipaddr, g_bootconfig.tftp_port, TFTPOP_RRQ, (char *)argv[4], (unsigned int)buf, &len) == 0) {
			if (strcmp(argv[6], "dtb") == 0) {
				net_dtb_buf = malloc(len);
				net_dtb_len = len;
				memcpy(net_dtb_buf, buf, len);
				return;
			}
			printf("tftp finished %s. address: 0x%x,transfer_len: %d\n", argv[4], buf, len);
			if (strcmp(argv[6], "yaffs") == 0 || strcmp(argv[6], "yaffs2") == 0)
				flash_download(&argv[2], buf, len, 1);
			else if (net_dtb_len != 0 && strcmp(argv[6], "kernel") == 0) {
				tmp = malloc(len + net_dtb_len);
				memcpy(tmp, net_dtb_buf, net_dtb_len);
				memcpy(tmp + net_dtb_len, buf, len);
				flash_download(&argv[2], tmp, len + net_dtb_len, 0);
				if (tmp)
					free(tmp);
				if (net_dtb_buf)
					free(net_dtb_buf);
			} else
				flash_download(&argv[2], buf, len, 0);
		}

		if (size < len)
			printf("warning: (malloc file len = %d) < (tftp transfer size = %d)\n", size, len);

		if (buf != (char *)DRAMBASE)
			free(buf);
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
		{NULL, 0},
	};

	static struct info_list_struct s_fiq_info_list[] = {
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
		FLASH_UNLOCK_OR_RETURN(1304)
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

SUBCOMMAND(flash, switch, flash_switch_cmd, "<type> : type 0:spinor 1:spinand 2:normal nand 3:extend spinor", 0);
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
	FLASH_UNLOCK_OR_RETURN(1364)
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
	FLASH_UNLOCK_OR_RETURN(1405)
	gxflash_pageprogram(to, (unsigned char *)from, len);
	printf("done\n");
}

SUBCOMMAND(flash, eraseall, flash_eraseall, " -- erases all serial flash memory", 0);
void flash_eraseall(int argc, const char **argv)
{
	printf("Erasing... ");
	FLASH_UNLOCK_OR_RETURN(1417)
	gxflash_chiperase();
	printf("done\n");
}

SUBCOMMAND(flash, erase, flash_erase, "<partition name> |[nospread] <addr> <length> -- erases one or more sectors of serial flash memory", 0);
void flash_erase(int argc, const char **argv)
{
	unsigned int addr, len, start, end;
	struct partition_info *p;
	int nospread;

	if (argc < 3) {
		printf("Specify partition or address and length to erase\n");
		return;
	}

	if (argc == 3) {
		p = partition_get(argv[2]);
		if (p != NULL) {
			printf("Erase partition '%s' ...\n", argv[2]);
			FLASH_UNLOCK_OR_RETURN(1439)
			partition_erase(p);
		} else
			printf("Error partition name.\n");
		return;
	}

	nospread = 0;
	if (strcmp(argv[2], "nospread") == 0)
		nospread = 1;
	if (nospread && argc <= 4) {
		printf("parameters not enough.\n");
		return;
	}
	if (nospread) {
		addr = atoi(argv[3]);
		len = atoi(argv[4]);
	} else {
		addr = atoi(argv[2]);
		len = atoi(argv[3]);
	}

	gxflash_calcblockrange(addr, len, &start, &end);
	printf("Erasing...\n");
	FLASH_UNLOCK_OR_RETURN(1465)
	if (nospread)
		gxflash_eraseblock(addr, len);
	else
		gxflash_erasedata(addr, len);
	printf("done\n");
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

			if ((ipv4_tftp(ipaddr, g_bootconfig.tftp_port, TFTPOP_RRQ, (char *)argv[3], addr, &len)) == 0) {
				printf("tftp finished, %s: 0x%x 0x%x\n", string_ip, len, addr);
			}
		}
	}
}

#endif

#ifdef CONFIG_ENABLE_USB
extern int au_usb_stor_curr_dev;
static unsigned int usb_dtb_len;
static char *usb_dtb_buf;
static block_dev_desc_t *stor_dev;

static int usb_cmd_init(const char *filename, unsigned long *size)
{
	unsigned long fsize = 0;
	int parts, i;

	if (au_usb_stor_curr_dev == -1) {
		if (usb_stop() < 0) {
			printf("usb_stop failed\n");
			return -1;
		}
		if (usb_init() < 0) {
			printf("usb_init failed\n");
			return -1;
		}
		au_usb_stor_curr_dev = usb_stor_scan(0);
		if (au_usb_stor_curr_dev == -1) {
			printf("No device found. Not initialized?\n");
			return -1;
		}
		stor_dev = usb_stor_get_dev(0);
		if (stor_dev == NULL) {
			printf("uknown device type\n");
			return -1;
		}
		parts = get_partition_num_dos(stor_dev, 0, 0);
		printf("Find  %d parts\n", parts);
		print_part_dos(stor_dev);
	} else
		parts = 0;

	for (i = 1; i < 11; i++) {
		if (fat_register_device(stor_dev, i) != 0) {
			printf("Unable to use USB %d:%d for fatls\n", au_usb_stor_curr_dev, i);
			continue;
		}
		if (file_fat_detectfs() != 0) {
			printf("USB %d: %d file_fat_detectfs failed\n", au_usb_stor_curr_dev, i);
			continue;
		}
		if (filename == NULL)
			return 0;
		fat_size(filename, &fsize);
		if (fsize != 0) {
			*size = fsize;
			return 0;
		}
	}

	printf("Error: Not Find, Find %d parts\n", parts);
	return 0;
}

static void usb_cmd_stop(void)
{
	if (usb_stop() < 0)
		printf("usb_stop failed\n");
	au_usb_stor_curr_dev = -1;
}

COMMAND(usbdump, command_usbdump, "<partition name|flash addr> <file name> <dump size> -- dump according usb. ");
void command_usbdump(int argc, const char **argv)
{
	loff_t actwrite = 0;
	unsigned long size;
	unsigned int len;
	char *buf;

	if (argc < 2) {
		printf("error: parameters not enough(%d).\n", argc);
		return;
	}

	len = atoi(argv[2]);
	buf = malloc(len);
	if (buf == NULL) {
		printf("error: malloc failed.\n");
		goto stop;
	}

	flash_dump(&argv[1], buf, len);
	usb_cmd_init(NULL, &size);
	if (file_fat_write(argv[3], buf, 0, len, &actwrite) == -1)
		printf("error: file fat write return -1,file(%s) len(%d) actwrite(%d).\n", argv[2], len, actwrite);
	else
		printf("actually write file(%s) length 0x%x.\n", argv[2], len);
	goto out;
stop:
	usb_cmd_stop();
	return;
out:
	free(buf);
	goto stop;
}

COMMAND(usbdown, command_usbdown, "<partition name|flash addr> <file name> [yaffs|wholebin] -- download according usb. ");
void command_usbdown(int argc, const char **argv)
{
	unsigned long size = 0;
	char *buf, *tmp;

	if (argc < 3) {
		printf("error: parameters not enough.\n");
		return;
	}

	usb_cmd_init(argv[2], &size);

	if (strcmp(argv[3], "dtb") == 0) {
		usb_dtb_buf = malloc(size);
		if (usb_dtb_buf == NULL)
			goto nomem;
		if (file_fat_read(argv[2], usb_dtb_buf, size) == -1) {
			printf("error: file fat read return -1, please check the file exists.\n");
			usb_dtb_len = 0;
		} else {
			usb_dtb_len = size;
			printf("actually read file(%s) length 0x%x.\n", argv[2], size);
		}
		goto stop;
	}

	buf = malloc(size);
	if (buf == NULL) {
nomem:
		printf("error: malloc failed.\n");
		goto stop;
	}

	if (file_fat_read(argv[2], buf, size) == -1) {
		printf("error: file fat read return -1, please check the file exists.\n");
		goto out;
	}
	printf("actually read file(%s) length 0x%x.\n", argv[2], size);

	if (strcmp(argv[3], "wholebin") == 0 && flash_get_type() != 0)
		flash_download_wholebin(buf);
	else if (strcmp(argv[3], "yaffs") == 0 || strcmp(argv[3], "yaffs2") == 0)
		flash_download(&argv[1], buf, size, 1);
	else if (usb_dtb_len != 0 && strcmp(argv[3], "kernel") == 0) {
		tmp = malloc(size + usb_dtb_len);
		memcpy(tmp, usb_dtb_buf, usb_dtb_len);
		memcpy(tmp + usb_dtb_len, buf, size);
		flash_download(&argv[1], tmp, size + usb_dtb_len, 0);
		printf("allsize : %d = 0x%x\n", size + usb_dtb_len, size + usb_dtb_len);
		if (tmp)
			free(tmp);
		if (usb_dtb_buf)
			free(usb_dtb_buf);
	} else
		flash_download(&argv[1], buf, size, 0);
	goto out;
stop:
	usb_cmd_stop();
	return;
out:
	free(buf);
	goto stop;
}

/* bootusb: boot Linux straight from the USB stick -- nothing is written to flash.
 * Port of gxloader_usb's boot_from_usb (sub_93F67290):
 *   dtb -> 0x92000000; uImage -> scratch buffer -> decompress to its load
 *   address (0x90000000); *0xA030A14C |= (1<<22)|(1<<23); dcache + icache
 *   flush; jump to the kernel with r2 = 0x20150401 (magic), r3 = dtb.
 * Files come from the stick's FAT partition: "uImage" and "gx6605s.dtb" by
 * default, or: bootusb [kernel file] [dtb file]. */
#define BOOTUSB_DTB_ADDR	0x92000000
#define BOOTUSB_MAGIC		0x20150401
extern void dcache_flush(void);
extern void icache_flush(void);

/* CK610 cache configuration handed to the kernel.
 * Our stage1 (gx3201_start.S) leaves the cache control register CCR (cr18) at
 * 0x0004007d (bit 18 "double cache line") and the hint register (cr30) at 0x14.
 * The vendor 4.9 kernel reprograms both from its dtb (ccr = 0x7d, hint = 0x1c),
 * but mainline never touches them, and with the loader's values it suffers
 * single-word memory corruption (found with SLUB redzones + memtest). Bisected
 * on hardware: CCR bit 18 is the cause (0x4007d: 45 SLUB reports; 0x7d with
 * either hint: 0). Mainline's CK610 cache code works in 16-byte lines, and
 * with double cache lines each line op only covers half a line. So bootusb
 * hands over the vendor values; "handoff [ccr] [hint]" overrides them. */
static unsigned int handoff_ccr = 0x7d;
static unsigned int handoff_hint = 0x1c;

static unsigned int read_ccr(void)
{
	unsigned int v;
	asm volatile("mfcr %0, cr18" : "=r"(v));
	return v;
}

static unsigned int read_hint(void)
{
	unsigned int v;
	asm volatile("mfcr %0, cr30" : "=r"(v));
	return v;
}

/* Write back + invalidate both caches (cr17 = 0x33), switch CCR/hint, then
 * write back + invalidate again, as the cache geometry may have changed. */
static void handoff_cache_config(void)
{
	unsigned int op = 0x33;

	asm volatile("mtcr %0, cr17\n\t"
		     "mtcr %1, cr30\n\t"
		     "mtcr %2, cr18\n\t"
		     "mtcr %0, cr17\n\t"
		     "sync\n\t"
		     : : "r"(op), "r"(handoff_hint), "r"(handoff_ccr) : "memory");
}

/* HDMI console for Linux: a 1920x1080 RGB565 framebuffer on the VPU OSD layer,
 * set up here and described to the kernel as a "simple-framebuffer" (dts:
 * reg = <0x13a00000 0x3f4800>, stride 3840, format "r5g6b5", region reserved
 * no-map). The OSD layer sits above the logo's PIC layer, so this is done at
 * handoff, not at boot. Same programming as the vendor ncfb driver with its
 * two display bugs fixed: the anti-flicker filter (a [1/4 1/2 1/4] vertical
 * blur meant for interlaced SD) is off, and the region starts at x = 0 (ncfb
 * used 64). For 16 bpp the VPU fetches with byte sequence CDAB_GHEF, which
 * also applies to the region head, so its words are stored halfword-swapped. */
#define HANDOFF_FB_PHYS		0x13A00000u
#define HANDOFF_FB_W		1920u
#define HANDOFF_FB_H		1080u
#define HANDOFF_FB_SIZE		(HANDOFF_FB_W * HANDOFF_FB_H * 2)	/* 0x3f4800 */
#define HANDOFF_OSD_HEAD_PHYS	0x13DF5000u	/* first page after the framebuffer */
#define UNCACHED(pa)		(0xA0000000u | (pa))

#define VPU_REG(off)		(*(volatile unsigned int *)(0xA4800000u + (off)))
#define VPU_OSD_CTRL		0x090
#define VPU_OSD_FIRST_HEAD	0x094
#define VPU_OSD_VIEW_SIZE	0x098
#define VPU_OSD_ZOOM		0x09c
#define VPU_OSD_PHASE_0		0x0a8
#define VPU_OSD_POSITION	0x0ac
#define VPU_SYS_PARA		0x0e8
#define VPU_BUFF_CTRL2		0x0f0
#define OSD_CTRL_EN		(1u << 0)
#define OSD_CTRL_ZOOM_MODE_EN_IPS (1u << 25)	/* set for true-colour formats */
#define OSD_CTRL_ANTI_FLICKER	(1u << 29)
#define OSD_CTRL_ZOOM_MODE	(1u << 31)	/* vendor sets it with anti-flicker off */
#define BYTESEQ_CDAB_GHEF	4u

static unsigned int hswap(unsigned int v)
{
	return (v << 16) | (v >> 16);
}

static void handoff_osd_console(void)
{
	volatile unsigned int *head = (volatile unsigned int *)UNCACHED(HANDOFF_OSD_HEAD_PHYS);
	unsigned int v, req;

	VPU_REG(VPU_OSD_CTRL) &= ~OSD_CTRL_EN;
	memset((void *)UNCACHED(HANDOFF_FB_PHYS), 0, HANDOFF_FB_SIZE);	/* black */

	/* region head: CTRL (RGB565 = colour type 6, mix weight 0x7f, global
	 * alpha), CLUT ptr, x range, y range, data, next (self), list end +
	 * baseline (stride in pixels) */
	head[0] = hswap((6u << 10) | (0x7fu << 16) | (1u << 23));
	head[1] = 0;
	head[2] = hswap((HANDOFF_FB_W - 1) << 16);
	head[3] = hswap((HANDOFF_FB_H - 1) << 16);
	head[4] = hswap(HANDOFF_FB_PHYS);
	head[5] = hswap(HANDOFF_OSD_HEAD_PHYS);
	head[6] = hswap((1u << 31) | HANDOFF_FB_W);

	/* VPU byte sequence for 16 bpp (ncfb VPU_SET_RW_BYTESEQ) */
	v = VPU_REG(VPU_SYS_PARA);
	v &= ~((0x3u << 20) | (1u << 28) | (0x7u << 12));
	v |= ((BYTESEQ_CDAB_GHEF & 3) << 20) | ((BYTESEQ_CDAB_GHEF >> 2) << 28) |
	     ((BYTESEQ_CDAB_GHEF & 7) << 12);
	VPU_REG(VPU_SYS_PARA) = v;

	/* fetch request length: width * 2 / 4 rounded down to 128, 128..896 */
	req = HANDOFF_FB_W * 2 / 4 / 128 * 128;
	if (req < 128)
		req = 128;
	if (req > 896)
		req = 896;
	VPU_REG(VPU_BUFF_CTRL2) = (VPU_REG(VPU_BUFF_CTRL2) & ~0x7ffu) | req;

	VPU_REG(VPU_OSD_POSITION) = 0;
	VPU_REG(VPU_OSD_VIEW_SIZE) = (HANDOFF_FB_H << 16) | HANDOFF_FB_W;
	VPU_REG(VPU_OSD_ZOOM) = 0x10001000;		/* 1:1 */
	VPU_REG(VPU_OSD_PHASE_0) = 0x0000ff00;		/* no vertical filter */
	v = VPU_REG(VPU_OSD_CTRL);
	v &= ~OSD_CTRL_ANTI_FLICKER;
	v |= OSD_CTRL_ZOOM_MODE_EN_IPS | OSD_CTRL_ZOOM_MODE;
	VPU_REG(VPU_OSD_CTRL) = v;
	VPU_REG(VPU_OSD_FIRST_HEAD) = HANDOFF_OSD_HEAD_PHYS;
	VPU_REG(VPU_OSD_CTRL) |= OSD_CTRL_EN;
}

COMMAND(handoff, command_handoff, "[ccr] [hint] -- show/set the CK610 CCR (cr18) and hint (cr30) bootusb hands to the kernel");
void command_handoff(int argc, const char **argv)
{
	if (argc > 1)
		handoff_ccr = (unsigned int)simple_strtoull(argv[1], NULL, 16);
	if (argc > 2)
		handoff_hint = (unsigned int)simple_strtoull(argv[2], NULL, 16);
	printf("handoff: kernel gets CCR 0x%x hint 0x%x (loader runs with CCR 0x%x hint 0x%x)\n",
	       handoff_ccr, handoff_hint, read_ccr(), read_hint());
}

COMMAND(bootusb, command_bootusb, "[kernel] [dtb] -- boot linux from usb, no flashing (default uImage gx6605s.dtb). ");
void command_bootusb(int argc, const char **argv)
{
	const char *kname = (argc > 1) ? argv[1] : "uImage";
	const char *dname = (argc > 2) ? argv[2] : "gx6605s.dtb";
	unsigned long dsize = 0, ksize = 0, dest = 0;
	char *kbuf;
	void (*theKernel)(unsigned int, unsigned int);

	/* 1. device tree -> fixed address */
	if (usb_cmd_init(dname, &dsize) < 0 || dsize == 0) {
		printf("bootusb: %s not found\n", dname);
		goto stop;
	}
	if (file_fat_read(dname, (void *)BOOTUSB_DTB_ADDR, dsize) == -1) {
		printf("bootusb: read %s failed\n", dname);
		goto stop;
	}
	printf("bootusb: %s -> 0x%x (%d bytes)\n", dname, BOOTUSB_DTB_ADDR, (int)dsize);

	/* 2. uImage -> scratch buffer */
	if (usb_cmd_init(kname, &ksize) < 0 || ksize == 0) {
		printf("bootusb: %s not found\n", kname);
		goto stop;
	}
	kbuf = malloc(ksize);
	if (kbuf == NULL) {
		printf("bootusb: malloc %d failed\n", (int)ksize);
		goto stop;
	}
	if (file_fat_read(kname, kbuf, ksize) == -1) {
		printf("bootusb: read %s failed\n", kname);
		free(kbuf);
		goto stop;
	}
	printf("bootusb: %s read (%d bytes)\n", kname, (int)ksize);
	usb_cmd_stop();

	/* 3. uImage header check, then decompress to the image's load address */
	if (uImage_load.check_magic(kbuf) != 0) {
		printf("bootusb: %s is not a uImage\n", kname);
		free(kbuf);
		return;
	}
	if (uImage_load.load_kernel(&dest, kbuf, kname) == 0) {
		printf("bootusb: kernel decompress failed\n");
		free(kbuf);
		return;
	}
	free(kbuf);

	/* 4. the same config poke gxloader_usb does right before the jump */
	*(volatile unsigned int *)0xA030A14C |= (1u << 22) | (1u << 23);

	/* 4b. turn off the boot logo's layer (VPU PIC_CTRL bit 0) so Linux gets a
	 * clean display. Linux's ncfb only drives the OSD layer and never touches
	 * PIC, and the logo buffer (0x930E7000 = phys 0x130E7000) lies inside the
	 * ncfb framebuffer (phys 0x13000000..), so a live PIC layer shows that
	 * memory as video: green with text streaks around the 1280x680 console
	 * (HW-verified). Under the stock loader Linux also finds PIC_CTRL = 0x1040. */
	*(volatile unsigned int *)0xA4800040 &= ~1u;

	/* 4c. a black 1080p OSD framebuffer for Linux's simple-framebuffer
	 * (see handoff_osd_console above); the vendor ncfb reprograms it anyway */
	handoff_osd_console();

	/* 5. push the image out of dcache and drop stale icache lines */
	printf("Let's Start the kernel (entry 0x%x, dtb 0x%x, CCR 0x%x hint 0x%x)\n",
	       (unsigned int)dest, BOOTUSB_DTB_ADDR, handoff_ccr, handoff_hint);
	dcache_flush();
	icache_flush();

	/* 6. the cache configuration the kernel expects (see handoff above),
	 * then jump: csky abiv1 passes arg0 in r2, arg1 in r3 */
	handoff_cache_config();
	theKernel = (void (*)(unsigned int, unsigned int))dest;
	theKernel(BOOTUSB_MAGIC, BOOTUSB_DTB_ADDR);
	return;
stop:
	usb_cmd_stop();
}
#endif
