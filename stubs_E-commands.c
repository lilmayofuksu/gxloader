#include "stdio.h"

int __attribute__((weak)) gx_otp_write(unsigned int addr, unsigned int len, unsigned char *buf) { return -1; }
