#include "types.h"
#include "string.h"
#include "decompress.h"
#include "stdio.h"

int gunzip(unsigned char *inbuf, int len,
		int(*fill)(void*, unsigned int),
		int(*flush)(void*, unsigned int),
		unsigned char *output, int out_size,
		int *pos,
		void(*error_fn)(char *x));

int mini_gunzip(unsigned char *inbuf, int len,
		int(*fill)(void*, unsigned int),
		int(*flush)(void*, unsigned int),
		unsigned char *output, int out_size,
		int *pos,
		void(*error_fn)(char *x));

int unlzma(unsigned char *, int,
		int(*fill)(void*, unsigned int),
		int(*flush)(void*, unsigned int),
		unsigned char *output, int out_size,
		int *posp,
		void(*error)(char *x)
	  );

int unlzo(unsigned char *inbuf, int len,
		int(*fill)(void*, unsigned int),
		int(*flush)(void*, unsigned int),
		unsigned char *output, int out_size,
		int *pos,
		void(*error)(char *x));

static const struct compress_format {
	unsigned char magic[2];
	const char *name;
	decompress_fn decompressor;
} compressed_formats[] = {
	{ {0x1f, 0x8b}, "gzip", gunzip },
	{ {0x1f, 0x9e}, "gzip", gunzip },
	{ {0x42, 0x5a}, "bzip2", NULL },
	{ {0x5d, 0x00}, "lzma", unlzma },
	{ {0xfd, 0x37}, "xz", NULL },
	{ {0x89, 0x4c}, "lzo", NULL },
	{ {0x02, 0x21}, "lz4", NULL },
	{ {0, 0}, NULL, NULL }
};

error_fn error = NULL;

decompress_fn decompress_method(const unsigned char *inbuf, int len,
		const char **name)
{
	const struct compress_format *cf;

	if (len < 2) {
		if (name)
			*name = NULL;
		return NULL;
	}

	for (cf = compressed_formats; cf->name; cf++) {
		if (!memcmp(inbuf, cf->magic, 2))
			break;

	}
	if (name)
		*name = cf->name;
	return cf->decompressor;
}


int decompress(unsigned char *inbuf, int len, unsigned char *outbuf, int out_size)
{
	decompress_fn decompress;
	const char *compress_name;
	int res = -1;

	decompress = decompress_method(inbuf, len, &compress_name);

	if (decompress) {
		res = decompress(inbuf, len, NULL, NULL, outbuf, out_size, NULL, NULL);
	}

	return res;
}
