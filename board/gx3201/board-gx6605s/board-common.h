#include "stdio.h"
#include "io.h"
#include "util.h"
#include "string.h"
#include "config.h"
#include "partition.h"
#include "gx3201_gpio.h"
#include "gx_api.h"

#define ARRAY_END_FLAG			0xff
#define MULPIN_INVALID_VALUE		0xff
#define NOT_CONFIG			0xff

enum{
	_BOTTOM_,
	_RIGHT_,
	_TOP_,
	_LEFT_
};

struct mulpin_config_s{
	unsigned short num;
	unsigned char sel0;
	unsigned char sel1;
	unsigned char sel2;
	unsigned char fun;
};

void mulpin_init(void);
void gpio_init(void);
