/*****************************************
  Copyright (c) 2002-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

/* This file is part of the GX3XXX boot loader */

#ifndef __BOOTLOADER_BOOT_H
#define __BOOTLOADER_BOOT_H
#include "config.h"
#include "partition.h"

void run_kernel(u32 addr);
int doboot_kernel(struct partition_info *partition);
void gx_show_logo(void);
int memsize_parse(unsigned long *p_act_size);
#endif				// __BOOTLOADER_BOOT_H
