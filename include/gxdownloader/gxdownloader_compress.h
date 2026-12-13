#ifndef _COMPRESS_H_
#define _COMPRESS_H_

#include "gxdownloader_defs.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

//typedef unsigned int   size_t;
typedef unsigned char  uch;
typedef unsigned short ush;
typedef unsigned long  ulg;

ulg decompress_kernel(ulg   input_start,
                  ulg   input_end,
                  ulg   output_start, 
                  ulg   free_mem_ptr_p, 
                  ulg   free_mem_ptr_end_p);

#endif

