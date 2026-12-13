#include "fat.h"
#include "usb.h"
#include "stdio.h"

int au_usb_stor_curr_dev = -1; /* current device */
int usb_example(void)
{
	block_dev_desc_t *stor_dev;
	int res = 0;
	/* start USB */
	if (usb_stop() < 0) {
		printf("usb_stop failed\n");
		return -1;
	}
	if (usb_init() < 0) {
		printf("usb_init failed\n");
		return -1;
	}
	/*
	 * check whether a storage device is attached (assume that it's
	 * a USB memory stick, since nothing else should be attached).
	 */
	au_usb_stor_curr_dev = usb_stor_scan(0);
	if (au_usb_stor_curr_dev == -1) {
		printf("No device found. Not initialized?\n");
		res = -1;
		goto xit;
	}
	/* check whether it has a partition table */
	stor_dev = usb_stor_get_dev(0);
	if (stor_dev == NULL) {
		printf("uknown device type\n");
		res = -1;
		goto xit;
	}

	if (fat_register_device(stor_dev, 1) != 0) {
		printf("Unable to use USB %d:%d for fatls\n",
			au_usb_stor_curr_dev, 1);
		res = -1;
		goto xit;
	}

	if (file_fat_detectfs() != 0) {
		printf("file_fat_detectfs failed\n");
	}

	if (file_fat_ls("/") != 0)
		printf("file_fat_ls error.\n");

	file_fat_read("/test_case/boot", (char*)0x90000000, 0x1000000);
 xit:
	//usb_stop();
	return res;	
}

