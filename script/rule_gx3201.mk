#/*
# * =====================================================================================
# *
# *       Filename:  rule_CK_GX3201.mk
# *
# *       Compiler:  gcc
# *       Company:  Hangzhou Nationalchip Science&Technology Co.Ltd.
# *
# * =====================================================================================
# */
# Memory layout arithmetic

REG_ADDR_HEAD	    = a
DRAM_ADDR_HEAD	    = 9
DRAMBASE            = 0x$(DRAM_ADDR_HEAD)0000000
SRAMBASE	    = 0x$(REG_ADDR_HEAD)0100000

STACK_SIZE          = 2
QUARTER             = 4
QDRAM_SIZE          = $(shell expr $(DRAM_SIZE) / $(QUARTER))
LOADERBASE_TMP1     = $(shell expr $(DRAM_SIZE) - $(HOLE_SIZE))
LOADERBASE_TMP2     = $(shell expr $(LOADERBASE_TMP1) - $(QDRAM_SIZE))
LOADERBASE_TMP3     = $(shell expr $(LOADERBASE_TMP2) - $(STACK_SIZE))
LOADERBASE          = 0x$(DRAM_ADDR_HEAD)$(shell printf %02x $(LOADERBASE_TMP3))80000
STACKOFFSET         = 0x$(shell printf %x $(LOADERBASE_TMP2))00000

# Object files
SOBJS-y = cpu/ck/$(CONFIG_CPU)/$(CONFIG_CPU)_start.o
COBJS-y = cpu/ck/$(CONFIG_CPU)/$(CONFIG_CPU)_pll_mini.o \
	cpu/ck/$(CONFIG_CPU)/$(CONFIG_CPU)_pll_full.o \
	cpu/ck/$(CONFIG_CPU)/$(CONFIG_CPU)_sdram.o

ifeq ($(ENABLE_GXDOWNLOADER_BIN), y)
COBJS-y += tools/gxdownloader/gxdownloader_copy.o
else
COBJS-y += cpu/copy.o
endif

COBJS-$(ENABLE_MEMORY) += memtest.o

ifeq ($(ENABLE_GXDOWNLOADER_BIN), y)
COBJS-y += tools/gxdownloader/gxdownloader_main.o
else
COBJS-y += main.o
endif

COBJS-y += drivers/serial/uart.o  \
	partition.o            \
	boot.o                 \
	commands.o             \
	bootconfig.o           \
	common/util.o          \
	common/crc32.o         \
	load_kernel/load_kernel.o  \
	cpu/ck/cpu_configure.o

COBJS-y += libc/q_malloc.o    \
	libc/vsprintf.o    \
	libc/fakelibc.o    \
	libc/string.o

COBJS-y += common/decompress/decompress.o         \
	common/decompress/decompress_unlzma.o  \
	common/decompress/decompress_unlzo.o   \
	common/decompress/decompress_inflate.o
COBJS-y += common/decompress/zlib.o
COBJS-y += common/decompress/zlib_inflate/inffast.o common/decompress/zlib_inflate/inflate.o common/decompress/zlib_inflate/inftrees.o

COBJS-$(ENABLE_TEST) += test/gxloader_test.o
COBJS-y += stubs_A1-partition.o
COBJS-y += stubs_E-commands.o
COBJS-y += partition_search.o

COBJS-$(ENABLE_OTA) += ota/gxota.o \
		       board/gx3201/panel.o

COBJS-$(ENABLE_LIB) += ate/gxate.o

COBJS-$(ENABLE_IRR) += 	drivers/irr/irr.o \
	drivers/irr/kfifo.o

COBJS-$(ENABLE_I2C)  += drivers/i2c/i2c.o
COBJS-$(ENABLE_RTC)  += drivers/rtc/rtc.o
COBJS-$(ENABLE_DMA)  += drivers/dma/dma.o drivers/rtc/rtc.o

COBJS-y += board/$(CONFIG_CPU)/$(CONFIG_CPU)_api.o              \
	board/$(CONFIG_CPU)/board-$(BOARD)/board-init.o                \
	board/$(CONFIG_CPU)/board-$(BOARD)/board-common.o                \
	drivers/flash/flash.o  bootmenu.o

COBJS-$(ENABLE_LOGO) += drivers/jpeg/gx3201_jpeg.o

COBJS-$(ENABLE_NANDFLASH) += drivers/flash/nand/nand.o        \
	drivers/flash/nand/nand_base.o   \
	drivers/flash/nand/nand_bbt.o    \
	drivers/flash/nand/nand_ecc.o    \
	drivers/flash/nand/nand_ids.o    \
	drivers/flash/nand/nand_util.o   \
	drivers/flash/nand/gx3201_nand.o \
	drivers/flash/nand/nand_porting_patch.o

ifeq ($(ENABLE_SPIFLASH), y)
COBJS-y += drivers/spi/spi.o
else
ifeq ($(ENABLE_SPINAND), y)
COBJS-y += drivers/spi/spi.o
endif
endif

COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/sflash.o   \
	drivers/flash/spinor/sflash-gx.o
COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/spi_nor.o
COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/spi_nor_ops.o
COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/gx_otp.o
COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/spi_nor_ids.o
COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/stubs_I1-spinor.o
COBJS-$(ENABLE_SPIFLASH) += drivers/spi/spi_core.o
COBJS-$(ENABLE_SPIFLASH) += drivers/spi/gx_spi.o
COBJS-$(ENABLE_SPIFLASH) += drivers/flash/spinor/gxspi_flash.o
drivers/flash/spinor/gxspi_flash.o: CFLAGS := $(subst -fno-strict-aliasing,,$(subst -Os,-O2,$(CFLAGS)))

COBJS-$(ENABLE_SPINAND) += drivers/flash/spinand/spinand_lld.o \
	drivers/flash/spinand/spinand_mtd.o

COBJS-$(ENABLE_FLASH_TEST) += drivers/flash/flash_test.o

COBJS-$(ENABLE_ROOTFS_ROMFS)  += load_kernel/romfs.o

COBJS-$(ENABLE_ZIMAGE)  += load_kernel/zImage.o

COBJS-$(ENABLE_UIMAGE)  += load_kernel/uImage.o

COBJS-$(ENABLE_ROOTFS_CRAMFS)  += \
	load_kernel/cramfs.o       \
	load_kernel/uncompress.o   \

COBJS-$(ENABLE_ROOTFS_YAFFS2) += fs/yaffs2/yaffscfg.o           \
	fs/yaffs2/yaffs_checkptrw.o    \
	fs/yaffs2/yaffs_ecc.o          \
	fs/yaffs2/yaffs_guts.o         \
	fs/yaffs2/yaffs_mtdif.o        \
	fs/yaffs2/yaffs_mtdif2.o       \
	fs/yaffs2/yaffs_nand.o         \
	fs/yaffs2/yaffs_packedtags1.o  \
	fs/yaffs2/yaffs_packedtags2.o  \
	fs/yaffs2/yaffs_qsort.o        \
	fs/yaffs2/yaffs_tagscompat.o   \
	fs/yaffs2/yaffs_tagsvalidity.o \

COBJS-$(ENABLE_USB) += \
	drivers/usb/host/ehci-hcd.o \
	drivers/usb/host/ehci-gx.o \
	common/usb.o \
	common/usb_hub.o \
	common/usb_storage.o \
	fs/fat/fat.o \
	fs/fat/file.o \
	fs/fat/part_dos.o \
	board/gx3201/usb_update.o


COBJS-$(ENABLE_NET) += \
	common/net/net.o            \
	common/net/net_ipv4.o       \
	common/net/net_ipv4_tftp.o  \
	common/net/net_ipv4_bootp.o \
	common/net/net_ipv4_dns.o   \
	common/net/synopsis.o       \
	common/net/synopGMAC_network_interface.o \
	common/net/synopGMAC_Dev.o

COBJS-$(ENABLE_GXDOWNLOADER_BIN) += \
	tools/gxdownloader/gxdownloader.o \
	tools/gxdownloader/driver/gxdownloader_compress.o \
	tools/gxdownloader/driver/gxdownloader_flash.o

COBJS-y += stubs_A2-boot.o
COBJS-y += stubs_D-board.o

ifeq ($(ENABLE_MEMORY), y)
EXTRA-OBJS += libc/language_c_libc_stdlib_rand.o
endif

$(SOBJS-y):%.o:%.S
	@echo [$(CC) compiling $@]
	@$(CC) $(CFLAGS) -DBOOT_FROM_FLASH -c $(CPPFLAGS) $< -o $@
$(COBJS-y):%.o:%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CFLAGS)  -c $(CPPFLAGS) $< -o $@

# automatically generated file
include/version_autogenerated.h: Makefile
	@echo "/*" > $@
	@echo " * Boot Loader Version" >> $@
	@echo " *" >> $@
	@echo " * This file is automatically generated from Makefile" >> $@
	@echo " */" >> $@
	@echo "" >> $@
	@echo "#ifndef __BOOTLOADER_VERSION_AUTOGENERATED_H" >> $@
	@echo "#define __BOOTLOADER_VERSION_AUTOGENERATED_H" >> $@
	@echo "" >> $@

##############################################################
#
## I   SOC architechture
#
##############################################################
	
	@echo "#define CONFIG_ARCH              \"$(CONFIG_ARCH)\"" >> $@
	@echo "#define CONFIG_ARCH_CKMMU              " >> $@
	@echo "#define CONFIG_ARCH_CKMMU_GX3201" >> $@
	@echo "#define CONFIG_CPU                   \"$(CONFIG_CPU)\"" >> $@
	@echo "#define CONFIG_REV                   \"$(CONFIG_CPU_REV)\"" >> $@
	@echo "#define CONFIG_ARCH_CKMMU_GX3201_REV   $(CONFIG_CPU_REV)" >> $@

	@echo "#define CONFIG_BOARD                 \"$(BOARD)\"" >> $@
	@echo "" >> $@
##################################################################
#
##II  OS CHOICE and Option
#
##################################################################
ifeq ($(ENABLE_DENALI_ELF), y)

	@echo "#define ENABLE_DENALI_ELF" >> $@

endif

ifeq ($(ENABLE_GXDOWNLOADER_BIN), y)

	@echo "#define ENABLE_GXDOWNLOADER_BIN" >> $@

endif

ifeq ($(ENABLE_ECOS_OS), y)
	
	@echo "#define CONFIG_ENABLE_ECOS" >> $@

ifdef CONFIG_ECOS_CMDLINE_$(CONFIG_CPU)
	@echo "#define CONFIG_ECOS_CMDLINE              \"$(CONFIG_ECOS_CMDLINE_$(CONFIG_CPU))\"" >> $@
endif

else
	@echo "#define CONFIG_ENABLE_LINUX" >> $@
endif

ifeq ($(ENABLE_CMDLINE), y)
	@echo "#define CONFIG_ENABLE_CMDLINE" >> $@
	@echo '#define CONFIG_CMDLINE_VALUE    $(CMDLINE_VALUE)' >> $@
endif

	@echo "#define DDR_FREQUENCY_CONFIG         $(DDR_FREQUENCY_CONFIG)" >> $@

ifeq ($(DVB_CHANNEL_S2), y)
	@echo "#define DVB_CHANNEL_S2" >> $@
else
ifeq ($(DVB_CHANNEL_C), y)
	@echo "#define DVB_CHANNEL_C" >> $@
endif
endif

	@echo "" >> $@

##################################################################
#
##III  Function module DMA and ATE will enable interrupts and MMU
#
##################################################################

ifeq ($(ENABLE_TEST), y)
	@echo "#define CONFIG_ENABLE_TEST" >> $@
endif

ifeq ($(ENABLE_FLASH_TEST), y)
	@echo "#define CONFIG_ENABLE_FLASH_TEST" >> $@
endif

ifeq ($(ENABLE_OTA), y)
	@echo "#define CONFIG_ENABLE_OTA" >> $@
endif

ifeq ($(ENABLE_DMA), y)
	@echo "#define CONFIG_ENABLE_DMA" >> $@
endif

ifeq ($(ENABLE_MEMORY), y)
	@echo "#define CONFIG_ENABLE_MEMORY" >> $@
endif

ifeq ($(ENABLE_LIB), y)
	@echo "#define CONFIG_ENABLE_LIB" >> $@
endif
	@echo "" >> $@

#################################################################
#
##IV Debug option
#
#################################################################
ifeq ($(ENABLE_RELEASE), n)
	@echo "#define CONFIG_DEVEL" >> $@
else
	@echo "#define CONFIG_RELEASE" >> $@
endif

ifeq ($(ENABLE_GDB_DEBUG), y)
	@echo "#define CONFIG_ENABLE_GDB_DEBUG" >> $@
endif

ifeq ($(ENABLE_FULLFUNCTION), y)
	@echo "#define CONFIG_ENABLE_FULLFUNCTION" >> $@
endif
	@echo "#define CONFIG_BOOTDELAY             $(CONFIG_BOOTDELAY)" >> $@
	@echo "#define CONFIG_AUTO_BOOT_CMD         \"$(CONFIG_AUTO_BOOT_CMD)\"" >> $@
	@echo "#define CONFIG_UART_PORT             $(CONFIG_UART_PORT)" >> $@
	@echo "#define CONFIG_UART_BAUDRATE         $(CONFIG_UART_BAUDRATE)" >> $@
	@echo "" >> $@
################################################################
#
##V PLL configure optition include GX3113 GX3201 etc
#
################################################################

	@echo "#define DEFAULT_EXT_CLOCK_XTAL      $(XTAL_CLOCK_FREQ)" >> $@

# CPU CLOCK CONFIG
ifeq ($(ENABLE_CPU_CLOCK_FREQ_189MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x0000a337" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_202MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x0000831d" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_229MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008321" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_243MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008323" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_270MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008327" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_297MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x0000832b" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_324MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x0000832f" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_337MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008331" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_351MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008333" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_364MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008335" >> $@
endif
ifeq ($(ENABLE_CPU_CLOCK_FREQ_378MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_CPUCLK_DIV            0x00020000" >> $@
	@echo "#define CONFIG_CPUCLK                0x00008337" >> $@
endif
	
# DDR CLOCK
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_378MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a036" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_364MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a034" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_351MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a032" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_337MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a030" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_324MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a02e" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_297MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a02a" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_270MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002a026" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_243MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002c046" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_229MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002c042" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_202MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002c03a" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_DDR_189MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_DDRCLK                0x002c036" >> $@
endif

# SDC CLOCK
ifeq ($(ENABLE_RAM_CLOCK_FREQ_SDC_94MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_SDCCLK                0x0000c337" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_SDC_168MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_SDCCLK                0x0000a331" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_SDC_175MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_SDCCLK                0x0000a333" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_SDC_189MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_SDCCLK                0x0000a337" >> $@
endif
ifeq ($(ENABLE_RAM_CLOCK_FREQ_SDC_237MHZ_$(CONFIG_CPU)), y)
	@echo "#define CONFIG_SDCCLK                0x0000a345" >> $@
endif

# MODCLK_SEL
	@echo "#define CONFIG_MODCLK_SEL            0x08002400" >> $@

# DDR PAHSE
	@echo "#define CONFIG_DDRDLL_PHASE          $(CONFIG_DDRDLL_PHASE_$(CONFIG_CPU))" >> $@

# DDRLATCLK
	@echo "#define CONFIG_DDRLATCLK             0x0013447b" >> $@

# RESET DRAM
	@echo "#define CONFIG_RESET_DRAM1           $(CONFIG_RESET_DRAM1_$(CONFIG_CPU))" >> $@
	@echo "#define CONFIG_RESET_DRAM2           $(CONFIG_RESET_DRAM2_$(CONFIG_CPU))" >> $@
#############in fact ,GX3200 need not to configure the DDR_SIZE#########
	@echo "#define CONFIG_DDRSIZE               $(DRAM_SIZE)" >> $@
	@echo "#define CONFIG_HOLESIZE              $(HOLE_SIZE)" >> $@
	@echo "#define CONFIG_FRAMECOUNT            $(FRAME_COUNT)" >> $@
	@echo "#define CONFIG_FREEBUFFERSIZE        $(FREEBUFFER_SIZE)" >> $@

	@echo "" >> $@

#############################################################
#
##VI FS/Flash support
#
#############################################################

ifeq ($(ENABLE_ROOTFS_ROMFS), y)
	@echo "#define CONFIG_ENABLE_ROOTFS_ROMFS" >> $@
	@echo "#define ROMFS_LOAD" >> $@
endif

ifeq ($(ENABLE_ZIMAGE), y)
	@echo "#define ZIMAGE_LOAD" >> $@
endif

ifeq ($(ENABLE_UIMAGE), y)
	@echo "#define UIMAGE_LOAD" >> $@
endif

ifeq ($(ENABLE_ROOTFS_CRAMFS), y)
	@echo "#define CONFIG_ENABLE_ROOTFS_CRAMFS" >> $@
	@echo "#define CRAMFS_LOAD" >> $@
endif

ifeq ($(ENABLE_ROOTFS_YAFFS2), y)
	@echo "#define CONFIG_ENABLE_ROOTFS_YAFFS2" >> $@
endif

ifeq ($(ENABLE_NANDFLASH), y)
	@echo "#define CONFIG_ENABLE_NANDFLASH" >> $@
endif

ifeq ($(ENABLE_SPIFLASH), y)
	
	@echo "#define CONFIG_ENABLE_SFLASH" >>$@
	
ifeq ($(ENABLE_SPI1), y)
	@echo "#define CONFIG_ENABLE_SPI1" >> $@
endif
ifeq ($(ENABLE_SPI2), y)
	@echo "#define CONFIG_ENABLE_SPI2" >> $@
endif
ifeq ($(ENABLE_SPI3), y)
	@echo "#define CONFIG_ENABLE_SPI3" >> $@
endif

endif

ifeq ($(ENABLE_SPINAND), y)
	@echo "#define CONFIG_ENABLE_SPINAND" >> $@
endif

	@echo "" >> $@

#############################################################
#
##VII Component configurations, usually you needn't modify them
#
#############################################################
ifeq ($(ENABLE_VEDIO), y)
	@echo "#define CONFIG_ENABLE_VEDIO" >> $@
endif

ifeq ($(ENABLE_IRQ), y)
	@echo "#define CONFIG_ENABLE_IRQ" >> $@
endif

ifeq ($(ENABLE_USB), y)
	@echo "#define CONFIG_ENABLE_USB" >> $@
endif

ifeq ($(ENABLE_NET), y)
	@echo "#define CONFIG_ENABLE_NET" >> $@
endif


ifeq ($(ENABLE_I2C), y)
	@echo "#define CONFIG_ENABLE_I2C" >> $@
endif

ifeq ($(ENABLE_RTC), y)
	@echo "#define CONFIG_ENABLE_RTC" >> $@
endif

ifeq ($(ENABLE_SMARTCARD1), y)
	@echo "#define CONFIG_ENABLE_SMARTCARD1" >> $@
endif

ifeq ($(ENABLE_SMARTCARD2), y)
	@echo "#define CONFIG_ENABLE_SMARTCARD2" >> $@
endif

ifeq ($(ENABLE_CLOSE_PINGPANG), y)
	@echo "#define CONFIG_ENABLE_CLOSE_PINGPANG" >> $@
endif



ifeq ($(ENABLE_LOGO), y)
	@echo "#define CONFIG_ENABLE_LOGO" >> $@
endif
ifeq ($(ENABLE_PAL), y)
	@echo "#define ENABLE_PAL" >> $@
endif
ifeq ($(ENABLE_PAL_M), y)
	@echo "#define ENABLE_PAL_M" >> $@
endif
ifeq ($(ENABLE_PAL_N), y)
	@echo "#define ENABLE_PAL_N" >> $@
endif
ifeq ($(ENABLE_PAL_NC), y)
	@echo "#define ENABLE_PAL_NC" >> $@
endif
ifeq ($(ENABLE_NTSC_M), y)
	@echo "#define ENABLE_NTSC_M" >> $@
endif
ifeq ($(ENABLE_NTSC_443), y)
	@echo "#define ENABLE_NTSC_443" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_480I), y)
	@echo "#define ENABLE_YPBPR_HDMI_480I" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_480P), y)
	@echo "#define ENABLE_YPBPR_HDMI_480P" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_576I), y)
	@echo "#define ENABLE_YPBPR_HDMI_576I" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_576P), y)
	@echo "#define ENABLE_YPBPR_HDMI_576P" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_720P_50HZ), y)
	@echo "#define ENABLE_YPBPR_HDMI_720P_50HZ" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_720P_60HZ), y)
	@echo "#define ENABLE_YPBPR_HDMI_720P_60HZ" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_1080I_50HZ), y)
	@echo "#define ENABLE_YPBPR_HDMI_1080I_50HZ" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_1080I_60HZ), y)
	@echo "#define ENABLE_YPBPR_HDMI_1080I_60HZ" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_1080P_50HZ), y)
	@echo "#define ENABLE_YPBPR_HDMI_1080P_50HZ" >> $@
endif
ifeq ($(ENABLE_YPBPR_HDMI_1080P_60HZ), y)
	@echo "#define ENABLE_YPBPR_HDMI_1080P_60HZ" >> $@
endif
	
	@echo "" >> $@
	
	@echo "#define DRAMBASE                     $(DRAMBASE)" >> $@
	@echo "#define SRAMBASE                     $(SRAMBASE)" >> $@

	@echo "#define STACKOFFSET                  $(STACKOFFSET)" >> $@
	@echo "#define BOOTLOADER_DRAMBASE          $(LOADERBASE)" >> $@
	@echo "" >> $@

	@echo "/* NOTE: here GX_PAGETABLE_BASE is just one relative address */" >> $@
	@echo "#define GX_PAGETABLE_BASE            0x00030000" >> $@
	
	@echo "#define GX_REG_VIRTUAL_BASE1         0x$(REG_ADDR_HEAD)0000000" >> $@
	@echo "#define GX_REG_VIRTUAL_BASE2         0x$(REG_ADDR_HEAD)0000000" >> $@

	@echo "" >> $@
	@echo "#define ROM_COPY_SIZE         $(ROM_COPY_SIZE)" >> $@

	@echo "#endif" >> $@

loader.bin : loader.elf
	@$(OBJCOPY) -Obinary $< $@
	@chmod a-x $@
	@mv $@ output/

ifeq ($(ENABLE_CONFIG_BOOT_TOOL), y)
GCC_EXTEND = -DSTAGE1_COUNT=1
else
GCC_EXTEND = -DSTAGE1_COUNT=5
endif

ifeq ($(ENABLE_GXDOWNLOADER_BIN), y)
loader-nandflash.bin : loader.elf
	@$(OBJCOPY) -Obinary -R .bss $< $@ \
		--change-section-lma .text=0x60000000 \
		--change-section-lma .data=0x60001000
	@chmod a-x $@
	@mv $@ output/
	@gcc $(GCC_EXTEND) tools/loader_write.c -o loader_write
	@./loader_write output/$@ output/loader-download.bin
	@mv output/loader-download.bin output/$@
	@rm loader_write
	@cd output/ && split -b 4k $@ tmp && mv tmpaa pgm_gx3201_boot.bin && rm tmpab tmpac tmpad tmpae && cat tmp* > pgm_gx3201_sdram_nand.bin && rm tmp* && xxd -i pgm_gx3201_boot.bin > pgm_gx3201_boot.h && xxd -i pgm_gx3201_sdram_nand.bin > pgm_gx3201_sdram_nand.h
else
loader-nandflash.bin : loader.elf
	@$(OBJCOPY) -Obinary -R .bss $< $@ \
		--change-section-lma .text=0x60000000 \
		--change-section-lma .data=0x60000ffc
	@xxd -c4 -p $@ > TEMP_FILE1
#	@sed -e '1i55AA55AA' TEMP_FILE1 > TEMP_FILE3
	@sed -e '1iAA55AA55' TEMP_FILE1 > TEMP_FILE3
	@xxd -r -c4 -p TEMP_FILE3 > $@
	@rm TEMP_FILE1 TEMP_FILE3
	@chmod a-x $@
	@mv $@ output/
	@gcc $(GCC_EXTEND) tools/loader_write.c -o loader_write
	@./loader_write output/$@ output/loader-download.bin
	@mv output/loader-download.bin output/$@
	@rm loader_write
endif

ifeq ($(ENABLE_GXDOWNLOADER_BIN), y)
#create gxdownloader_stage1(4k, no boot flag 0x55aa55aa) & gxdownloader_stage2
loader-sflash.bin: loader.elf
	@$(OBJCOPY) -Obinary -R .bss $< $@ \
		--change-section-lma .text=0x60000000 \
		--change-section-lma .data=0x60001000
	@chmod a-x $@
	@cp $@ output/
	@cd output/ && split -b 4k $@ tmp && mv tmpaa pgm_gx3201_boot.bin && cat tmp* > pgm_gx3201_sdram_spi.bin && rm tmp* && xxd -i pgm_gx3201_boot.bin > pgm_gx3201_boot.h && xxd -i pgm_gx3201_sdram_spi.bin > pgm_gx3201_sdram_spi.h
else
#.data lma addr must be 0x60001000-4
loader-sflash.bin: loader.elf
	@$(OBJCOPY) -Obinary $< $@ \
		--change-section-lma .text=0x60000000 \
		--change-section-lma .data=0x60000ffc
	@xxd -c4 -p $@ > TEMP_FILE1
#	@sed -e '1i55AA55AA' TEMP_FILE1 > TEMP_FILE3
	@sed -e '1iAA55AA55' TEMP_FILE1 > TEMP_FILE3
	@xxd -r -c4 -p TEMP_FILE3 > $@
	@rm TEMP_FILE1 TEMP_FILE3
	@chmod a-x $@
	@mv $@ output/
endif

libgxloader.a: $(COBJS-y) $(SOBJS-y)
	@$(AR) -rcs $@ $^
	@mv $@ output/
	@rm -f $(COBJS-y) $(SOBJS-y)

ifeq ($(ENABLE_GDB_DEBUG), y)
LD_FILE_NAME=gxloader_gdb.lds
else
ifeq ($(ENABLE_DENALI_ELF), y)
LD_FILE_NAME=gxloader_denali.lds
else
ifeq ($(ENABLE_GXDOWNLOADER_BIN), y)
LD_FILE_NAME=gxloader_gxdownloader.lds
else
LD_FILE_NAME=gxloader.lds
endif
endif
endif

ifeq ($(ENABLE_DENALI_ELF), y)
loader.elf: $(COBJS-y) $(SOBJS-y) $(EXTRA-OBJS)
	@$(LD) $(LDFLAGS) -Tcpu/ck/$(CONFIG_CPU)/$(LD_FILE_NAME) -o $@ $^ -L$(LIBGCC_PATH) -lgcc
	@$(OBJCOPY) -R .data -R .bss $@
	@rm -f $(COBJS-y) $(SOBJS-y)
else
loader.elf: $(COBJS-y) $(SOBJS-y) $(EXTRA-OBJS)
	@$(LD) $(LDFLAGS) -Tcpu/ck/$(CONFIG_CPU)/$(LD_FILE_NAME) -o $@ $^ -L$(LIBGCC_PATH) -lgcc
	@rm -f $(COBJS-y) $(SOBJS-y)
endif

#ifeq ($(ENABLE_LIB), y)
#loader-ate.elf: $(COBJS-y) $(SOBJS-y) $(EXTRA-OBJS)
#	@$(LD) $(LDFLAGS) -Tdata $(LOADERBASE) -Tcpu/ck/$(CONFIG_CPU)/gxloader.lds -o $@ $^ -L$(LIBGCC_PATH) -lgcc
#	@rm -f $(COBJS-y) $(SOBJS-y)
#endif

$(COBJS-y) : include/config.h Makefile
$(SOBJS-y) : include/config.h Makefile

drivers/flash/spinor/spi_nor.o: CFLAGS := $(subst -fno-strict-aliasing,,$(subst -Os,-O2,$(CFLAGS)))
drivers/flash/spinor/spi_nor_ops.o: CFLAGS := $(subst -fno-strict-aliasing,,$(subst -Os,-O2,$(CFLAGS)))
drivers/flash/spinor/spi_nor_ids.o: CFLAGS := $(subst -fno-strict-aliasing,,$(subst -Os,-O2,$(CFLAGS)))
