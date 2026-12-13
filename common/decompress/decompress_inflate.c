#include "stdio.h"
#include "string.h"

#if 0
#include "zlib_inflate/inftrees.c"
#include "zlib_inflate/inffast.c"
#include "zlib_inflate/inflate.c"
#else
#include "zlib.c"
#endif

#include "decompress.h"
#include "types.h"
#include "zlib.h"

#define	ZALLOC_ALIGNMENT	16
#define HEAD_CRC		2
#define EXTRA_FIELD		4
#define ORIG_NAME		8
#define COMMENT			0x10
#define RESERVED		0xe0
#define DEFLATED		8

static int zunzip(void *dst, int dstlen, unsigned char *src, unsigned long *lenp, int offset);

extern void *zcalloc(void *x, unsigned items, unsigned size);
extern void zcfree(void *x, void *addr, unsigned nb);

int INIT gunzip(unsigned char *buf, int len,
		int(*fill)(void*, unsigned int),
		int(*flush)(void*, unsigned int),
		unsigned char *out_buf, int out_size,
		int *pos,
		void(*error_fn)(char *x)) 
{
	int i, flags;

	/* skip header */
	i = 10;
	flags = buf[3];
	if (buf[2] != DEFLATED || (flags & RESERVED) != 0) {
		puts ("Error: Bad gzipped data\n");
		return (-1);
	}
	if ((flags & EXTRA_FIELD) != 0)
		i = 12 + buf[10] + (buf[11] << 8);
	if ((flags & ORIG_NAME) != 0)
		while (buf[i++] != 0)
			;
	if ((flags & COMMENT) != 0)
		while (buf[i++] != 0)
			;
	if ((flags & HEAD_CRC) != 0)
		i += 2;
	if (i >= len) {
		puts ("Error: gunzip out of data in header\n");
		return (-1);
	}

	return zunzip(out_buf, out_size, buf, (unsigned long *)&len, i);
}

static int zunzip(void *dst, int dstlen, unsigned char *src, unsigned long *lenp, int offset)
{
	z_stream s;
	int r;

	s.zalloc = zcalloc;
	s.zfree = zcfree;
	s.outcb = Z_NULL;

	r = inflateInit2(&s, -MAX_WBITS);
	if (r != Z_OK) {
		printf ("Error: inflateInit2() returned %d\n", r);
		return -1;
	}
	s.next_in = src + offset;
	s.avail_in = *lenp - offset;
	s.next_out = dst;
	s.avail_out = dstlen;
	r = inflate(&s, Z_FINISH);
	if ( r != Z_STREAM_END ) {
		printf ("Error: inflate() returned %d\n", r);
		inflateEnd(&s);
		return (-1);
	}
	*lenp = s.next_out - (unsigned char *) dst;
	inflateEnd(&s);

	return 0;
}

