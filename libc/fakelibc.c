// ctype.c
#include "stdio.h"
#include "string.h"

int isspace(int ch)
{
	return (ch == '\r' || ch == '\n' || ch == ' ' || ch == '\t') ? 1 : 0;
}

int isdigit(int ch)
{
	return (ch >= '0' && ch <= '9') ? 1 : 0;
}

int toupper(int ch)
{
	return (ch >= 'a' && ch <= 'z') ? ch - 'a' + 'A' : ch;
}

int tolower(int ch)
{
	return (ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch;
}

/*
 * add by chenxy
 */
int isxdigit(int ch)
{
	return ((ch >= '0' && ch <= '9')
			|| (ch >= 'a' && ch <= 'f')
			|| (ch >= 'A' && ch <= 'F')) ? 1 : 0;
}
int islower(int ch)
{
	return (ch >= 'a' && ch <= 'z') ? 1 : 0;
}

/*********************************************************/

#ifndef MULI_MEM
static int heap_inited = 0;

#include "q_malloc.h"
static struct qm_block* mem_block;
#define malloc_init(p, s) qm_malloc_init(p, s)
#define pkg_malloc(s)     qm_malloc(mem_block, (s))
#define pkg_realloc(p, s) qm_realloc(mem_block, (p), (s))
#define pkg_free(p)       qm_free(mem_block, (p))

void heap_init(void *startptr, unsigned int size)
{
	if (heap_inited)
		return;
	mem_block = malloc_init(startptr, size);
	if (mem_block == 0){
		printf("Too much pkg memory demanded: %d\n", size);
	}
	heap_inited = 1;
}

void *malloc_basic(int size)
{
	return pkg_malloc(size);
}

void free_basic(void *ptr)
{
	pkg_free(ptr);
}

void *malloc(int size)
{
	unsigned char *node;
	unsigned char *tmp, *ret;

#define PAGE_ALIGN (1 << 5)	//ck610 must addr 32bytes align, len 32bytes align

    unsigned int ssize = sizeof(void *) + size + PAGE_ALIGN;
    unsigned int *p;

    node = malloc_basic(ssize);
    if(node == NULL){
        return NULL;
    }

    tmp = node + sizeof(void *);

    ret = (unsigned char *)((unsigned int)(tmp + PAGE_ALIGN - 1) & (~(unsigned int)( PAGE_ALIGN - 1)));
    p   = (unsigned int *) (ret - 4);
    *p  = (unsigned int)node;

    return ret;
}

void free(void *ptr)
{
	if(ptr){
		void *tmp = (void *)(*(unsigned int *)((unsigned int)ptr - 4));
		if(tmp) free_basic(tmp);
	}
}

void *realloc(void *p, int size)
{
	return pkg_realloc(p, size);

}

#else
#include "q_malloc.h"
static int count = 0;
struct heap_block {
	struct qm_block* block;
	unsigned char *startptr;
	unsigned int size;
} mem_block[8];

void heap_init(void *startptr, unsigned int size)
{
	int i;

	for (i = 0; i < count; i++)
		if (mem_block[i].startptr == startptr)
			return;

	if (i == count && i < 8)  {
		mem_block[i].block = qm_malloc_init(startptr, size);
		if (mem_block[i].block == 0){
			printf("Too much pkg memory demanded: %d\n", size);
		}
		mem_block[i].startptr = startptr;
		mem_block[i].size     = size;
		count++;
	}
}

void *malloc_basic(int size)
{
	int i;
	void *p;
	
	for (i=0; i < count; i++) {
		if ((p = qm_malloc(mem_block[i].block, size)))
			return p;
	}

	return NULL;
}

void free_basic(void *ptr)
{
	int i;

	for (i=0; i < count; i++) {
		if ( (unsigned int)ptr >= (unsigned int)mem_block[i].startptr &&
				(unsigned int)ptr <= (unsigned int)(mem_block[i].startptr + mem_block[i].size))
		{
			qm_free(mem_block[i].block, ptr);
			break;
		}
	}
}

unsigned char *malloc(unsigned long size)
{
	unsigned char *node;
	unsigned char *tmp, *ret;

#define PAGE_ALIGN (1 << 5)	//ck610 must addr 32bytes align, len 32bytes align

    unsigned int ssize = sizeof(void *) + size + PAGE_ALIGN;
    unsigned int *p;

    node = malloc_basic(ssize);
    if(node == NULL){
        return NULL;
    }

    tmp = node + sizeof(void *);

    ret = (unsigned char *)((unsigned int)(tmp + PAGE_ALIGN - 1) & (~(unsigned int)( PAGE_ALIGN - 1)));
    p   = (unsigned int *) (ret - 4);
    *p  = (unsigned int)node;

    return ret;
}

void free(unsigned char *p)
{
	if(p){
		void *tmp = (void *)(*(unsigned int *)((unsigned int)p - 4));
		if(tmp) free_basic(tmp);
	}
}

void *realloc(void *ptr, int size)
{
	int i;

	for (i=0; i < count; i++) {
		if ( (unsigned int)ptr >= (unsigned int)mem_block[i].startptr &&
				(unsigned int)ptr <= (unsigned int)(mem_block[i].startptr + mem_block[i].size))
		{
			return qm_realloc(mem_block[i].block, ptr, size);
		}
	}

	return NULL;
}

#endif
//
// stdlib
//

unsigned int atoi(const char *str)
{
	const char *cp;
	unsigned int data = 0;

	if (str[0] == '0' && (str[1] == 'X' || str[1] == 'x'))
		return htoi(str + 2);

	for (cp = str, data = 0; *cp != 0; ++cp) {
		if (*cp >= '0' && *cp <= '9')
			data = data * 10 + *cp - '0';
		else
			break;
	}

	return data;
}

unsigned int htoi(const char *str)
{
	const char *cp;
	unsigned int data = 0, bdata = 0;

	for (cp = str, data = 0; *cp != 0; ++cp) {
		if (*cp >= '0' && *cp <= '9')
			bdata = *cp - '0';
		else if (*cp >= 'A' && *cp <= 'F')
			bdata = *cp - 'A' + 10;
		else if (*cp >= 'a' && *cp <= 'f')
			bdata = *cp - 'a' + 10;
		else
			break;
		data = (data << 4) | bdata;
	}

	return data;
}

/**
 * simple_strtoull - convert a string to an unsigned long long
 * @cp: The start of the string
 * @endp: A pointer to the end of the parsed string will be placed here
 * @base: The number base to use
 */
unsigned long long simple_strtoull(const char *cp,char **endp,unsigned int base)
{
	unsigned long long result = 0,value;

	if (!base) {
		base = 10;
		if (*cp == '0') {
			base = 8;
			cp++;
			if ((tolower(*cp) == 'x') && isxdigit(cp[1])) {
				cp++;
				base = 16;
			}
		}
	} else if (base == 16) {
		if (cp[0] == '0' && tolower(cp[1]) == 'x')
			cp += 2;
	}
	while (isxdigit(*cp)
	 && (value = isdigit(*cp) ? *cp-'0' : tolower(*cp)-'a'+10) < base) {
		result = result*base + value;
		cp++;
	}
	if (endp)
		*endp = (char *)cp;
	return result;
}

extern void uart_compatible_putc(int ch);
extern int uart_getc(void);


inline int putc(int ch)
{
	uart_compatible_putc(ch);

	return 0;
}

inline int getc(void)
{
	return uart_getc();
}

enum { GETSTR_ESCAPE = 0x01, GETSTR_APPEND = 0x02, GETSTR_APPENDDISP = 0x04 };

char *gets(char *str, int maxlen, int flag)
{
	int pos = 0;
	int ch;

	if (maxlen < 0)
		maxlen = 256;

	if (flag & GETSTR_APPEND) {
		while (str[pos] != 0) {
			if (flag & GETSTR_APPENDDISP)
				uart_compatible_putc(str[pos]);
			++pos;
		}
	}

	for (;;) {
		ch = uart_getc();

		// escape sequence (0x1b, ...)
		if (ch == 0x1b) {
			if (flag & GETSTR_ESCAPE) {
				str[pos] = 0;
				return NULL;
			}
		}

		if (ch == 0x7f)	// DEL
			ch = '\b';
		else if (ch == '\n')
			ch = '\r';

		if (ch != '\b')
			uart_compatible_putc(ch);
		if (ch == '\r') {
			uart_compatible_putc('\n');
			break;
		}
		else if (ch == '\b') {
			if (pos > 0) {
				--pos;
				uart_compatible_putc(ch);
				uart_compatible_putc(' ');
				uart_compatible_putc(ch);
			}
		}
		else {
			if (pos < maxlen - 2)
				str[pos++] = ch;
		}
	}

	str[pos] = 0;

	return str;
}

void puts(const char *t)
{
    while (*t) uart_compatible_putc(*t++);
}

void putnstr( const char* str, int n)
{
	while (n && *str != '\0') {
		uart_compatible_putc(*str) ;
		str++;
		n--;
	}
}

int printf(const char *fmt, ...)
{
	char buf[1024];

	va_list args;
	int i;

	va_start(args, fmt);
	i = vsprintf(buf, fmt, args);	/* hopefully i < sizeof(buf) */
	va_end(args);

	puts(buf);

	return i;
}

#define GETCMD_MAXBUF       1
#define GETCMD_MAXLEN       512

char *readline(const char *prompt)
{
	static char s_cmdbuf[GETCMD_MAXBUF][GETCMD_MAXLEN];
	static int s_cmdnum = 0;
	static char str[GETCMD_MAXLEN];

	int i, ch, len, cmdpos = s_cmdnum;
	int flag = GETSTR_ESCAPE | GETSTR_APPEND;

	str[0] = 0;
	printf(prompt);

	while (gets(str, GETCMD_MAXLEN, flag) == NULL) {
		// get the escape sequence
		ch = getc();
		if (ch != 0x5b)
			continue;
		ch = getc();

		if (ch == 0x33) {
			ch = getc();
			continue;
		} else if (ch == 0x41) {	// up
			if (cmdpos == 0)
				continue;
			--cmdpos;
		} else if (ch == 0x42) {	// down
			if (cmdpos == s_cmdnum)
				continue;
			++cmdpos;
		} else
			continue;

		// clear line
		for (len = strlen(str); len > 0; --len) {
			putc('\b');
			putc(' ');
			putc('\b');
		}

		// redisplay line
		if (cmdpos == s_cmdnum)
			str[0] = 0;
		else {
			strcpy(str, s_cmdbuf[cmdpos]);
			puts(str);
		}
	}

	if (str[0] != 0) {
		// process '!' history
		if (str[0] == '!') {
			for (i = s_cmdnum - 1; i >= 0; --i)
				if (strncmp(s_cmdbuf[i], str + 1, strlen(str) - 1) == 0) {
					strcpy(str, s_cmdbuf[i]);
					break;
				}
		}
		// append new command
		if (s_cmdnum > 0 && strcmp(s_cmdbuf[s_cmdnum - 1], str) == 0) ;
		else if (s_cmdnum == GETCMD_MAXBUF) {
			for (i = 0; i < GETCMD_MAXBUF - 1; ++i)
				strcpy(s_cmdbuf[i], s_cmdbuf[i + 1]);
		} else
			++s_cmdnum;

		strcpy(s_cmdbuf[s_cmdnum - 1], str);
	}

	return str;
}
