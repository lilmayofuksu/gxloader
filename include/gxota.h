/**
 *
 * @file        gxota.h
 * @brief
 * @version:    1.1.0
 * @date        12/07/2010 08:48:26 AM
 * @author      Li Xiaobin (lixb), lixb@nationalchip.com
 *
 */
#ifndef __GXOTA_H__
#define __GXOTA_H__

#include "partition.h"

void gxota_entry(void);
int doload_ota(struct partition_info* ota);

#endif /*__GXOTA_H__*/
