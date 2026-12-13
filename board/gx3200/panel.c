/*
 * =====================================================================================
 *
 *       Filename:  panel.c
 *
 *    Description:  
 *
 *        Version:  1.0
 *        Created:  03/21/2013 07:53:55 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (), 
 *        Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
 *
 * =====================================================================================
 */
#include "config.h"
#include "string.h"
#include "stdio.h"
#define FORCE_UPDATE_FLAG_LEN	8
#define USB_UPDATE_STR		"usb"
#define OTA_UPDATE_STR		"ota"
#define NET_UPDATE_STR		"net"

int ota_force_update(void)
{
	return -1;
}

int ota_force_update_example(void)
{	
	int key = 0;
	int ret = -1;
	char *p_flag = (char *)SRAMBASE;
	
	//clear flag
	memset(p_flag, 0, FORCE_UPDATE_FLAG_LEN);

	//check panel/irr key
	//key = key_check();
	
	//set flag
	switch(key){
		case 1:
			sprintf(p_flag, USB_UPDATE_STR);
			ret = 0;
			break;
		case 2:
			sprintf(p_flag, OTA_UPDATE_STR);
			ret = 0;
			break;
		case 3:
			sprintf(p_flag, NET_UPDATE_STR);
			ret = 0;
			break;
		default:
			break;
	}
	
	//return 0 will force update, return -1 will not force update.
	return ret;
}
