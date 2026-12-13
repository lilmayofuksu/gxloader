##############################################################################
#  						   CONFIDENTIAL								
#        Hangzhou GuoXin Science and Technology Co., Ltd.             
#                   (C)2007-2008, All right reserved
##############################################################################
# File Name : .gdbinit
# Author    : Baiwx 
# Project   : API
# Type      : GDB Debug Script
##############################################################################
# Purpose   : Invoking gdb will then start the simulator and load ELF into it. 
# 			  You should start gdb using a command like `ckcore-elf-gdb *.elf'.
#             This Script file is used for Ckcore.
##############################################################################
# Release History:
# VERSION      Date          AUTHOR         Description
#   0.1      2011.01.06    	  Baiwx          Creation
# 

target remote 192.168.120.204:2331
################################################
# SET CHIP TYPE CONFIG
################################################
set $GX3200_MPW2_BOARD                  =   0
set $GX3200_MPW3_BOARD                  =   1

# CPU CLOCK CHOISE
set $CPU_CLOCK_FREQ_189MHZ              =   0
set $CPU_CLOCK_FREQ_202MHZ              =   0
set $CPU_CLOCK_FREQ_229MHZ              =   0
set $CPU_CLOCK_FREQ_243MHZ              =   0
set $CPU_CLOCK_FREQ_270MHZ              =   0
set $CPU_CLOCK_FREQ_297MHZ              =   0
set $CPU_CLOCK_FREQ_324MHZ              =   0
set $CPU_CLOCK_FREQ_337MHZ              =   0
set $CPU_CLOCK_FREQ_351MHZ              =   0
set $CPU_CLOCK_FREQ_364MHZ              =   0
set $CPU_CLOCK_FREQ_378MHZ              =   0

# DDR SDRAM CLOCK CHOISE
set $RAM_CLOCK_FREQ_189MHZ              =   0
set $RAM_CLOCK_FREQ_202MHZ              =   0
set $RAM_CLOCK_FREQ_229MHZ              =   0
set $RAM_CLOCK_FREQ_243MHZ              =   0
set $RAM_CLOCK_FREQ_270MHZ              =   0
set $RAM_CLOCK_FREQ_297MHZ              =   0
set $RAM_CLOCK_FREQ_324MHZ              =   0
set $RAM_CLOCK_FREQ_337MHZ              =   0
set $RAM_CLOCK_FREQ_351MHZ              =   0
set $RAM_CLOCK_FREQ_364MHZ              =   0
set $RAM_CLOCK_FREQ_378MHZ              =   0
set $RAM_CLOCK_FREQ_396MHZ              =   1
# SDC CLOCK CHOISE
set $SDC_CLOCK_FREQ_94MHZ               =   0
set $SDC_CLOCK_FREQ_168MHZ              =   0
set $SDC_CLOCK_FREQ_175MHZ              =   0
set $SDC_CLOCK_FREQ_189MHZ              =   0
set $SDC_CLOCK_FREQ_229MHZ              =   1


################################################
set $CLKEN_USB_OPEN                     =   1
################################################

################################################
set $CLKEN_MAC_OPEN                     =   0
################################################

set *(int *)0x0050a134=(1<<9)
set *(int *)0x01800208 = 0
set *(int *)0x01800218 = 0
source gdbconfig

#set *(int *) 0x0050A130 &= ~((0x3 << 26)|(0x3 << 24)|(0x3 << 22)|(0x3 << 20))
#set *(int *) 0x0050A130 |= (0x1 << 26)|(0x1 << 24)|(0x0 << 22)|(0x0 << 20)

jtagstart

#版本标志，为0，表示Gxcore2087及以上版本，（须修改）
#set *(int *)0xc0004000 = 0
#
##cramfs类型，数值为2 
#set *(int *)0xc0004004 = 0x2
#
##key 
#set *(int *)0xc0004008 = 0xaa55aa55
#
##若为多块Flash存储设备，标志设备启动所在Flash的编号，默认为0，（须修改）
#set *(int *)0xc000400c = 0
#
##the partition_id of the ROOT， ROOT在Partition_Table中的位置，可能为4、6，（须添加）
#set *(int*)0xc0004010 = 4
#
##the addr for storing the booting type，指向存储启动方式标志字符串的内存地址，（须添加）
#set *(int*)0xc0004014 = (unsigned int *)0xc0004018
#
##启动方式，若为“flash”，表示Flash启动；若为“usb”，表示USB启动，（须添加）
#set *(int *)0xc0004018 = 'f'
#set *(int *)0xc0004019 = 'l'
#set *(int *)0xc000401a = 'a'
#set *(int *)0xc000401b = 's'
#set *(int *)0xc000401c = 'h'
set print pretty

#set *(int *)0xc000012c = 'g'
#set *(int *)0xc000012d = 'x'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = 'e'
#set *(int *)0xc0000130 = 'm'
#SEt *(int *)0xc0000131 = '='
#set *(int *)0xc0000132 = '6'
#set *(int *)0xc0000133 = '4'
#set *(int *)0xc0000134 = 'm'
#set *(int *)0xc0000135 = ' '
#set *(int *)0xc0000136 = 'm'
#set *(int *)0xc0000137 = 'e'
#set *(int *)0xc0000138 = 'm'
#set *(int *)0xc0000139 = '='
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = 'x'
#set *(int *)0xc000013c = '1'
#set *(int *)0xc000013d = 'a'
#set *(int *)0xc000013e = '0'
#set *(int *)0xc000013f = '0'
#set *(int *)0xc0000140 = '0'
#set *(int *)0xc0000141 = '0'
#set *(int *)0xc0000142 = '0'
#set *(int *)0xc0000143 = '@'
#set *(int *)0xc0000144 = '0'
#set *(int *)0xc0000145 = 'x'
#set *(int *)0xc0000146 = 'c'
#set *(int *)0xc0000147 = '0'
#set *(int *)0xc0000148 = '0'
#set *(int *)0xc0000149 = '0'
#set *(int *)0xc000014a = '0'
#set *(int *)0xc000014b = '0'
#set *(int *)0xc000014c = '0'
#set *(int *)0xc000014d = '0'
#set *(int *)0xc000014e = ' '
#set *(int *)0xc000014f = '\0'

set *(int *)0xc000012c = 'g'
set *(int *)0xc000012d = 'x'
set *(int *)0xc000012e = 'm'
set *(int *)0xc000012f = 'e'
set *(int *)0xc0000130 = 'm'
set *(int *)0xc0000131 = '='
set *(int *)0xc0000132 = '1'
set *(int *)0xc0000133 = '2'
set *(int *)0xc0000134 = '8'
set *(int *)0xc0000135 = 'm'
set *(int *)0xc0000136 = ' '
set *(int *)0xc0000137 = 'm'
set *(int *)0xc0000138 = 'e'
set *(int *)0xc0000139 = 'm'
set *(int *)0xc000013a = '='
set *(int *)0xc000013b = '0'
set *(int *)0xc000013c = 'x'
set *(int *)0xc000013d = '5'
set *(int *)0xc000013e = '0'
set *(int *)0xc000013f = '0'
set *(int *)0xc0000140 = '0'
set *(int *)0xc0000141 = '0'
set *(int *)0xc0000142 = '0'
set *(int *)0xc0000143 = '0'
set *(int *)0xc0000144 = '@'
set *(int *)0xc0000145 = '0'
set *(int *)0xc0000146 = 'x'
set *(int *)0xc0000147 = 'c'
set *(int *)0xc0000148 = '0'
set *(int *)0xc0000149 = '0'
set *(int *)0xc000014a = '0'
set *(int *)0xc000014b = '0'
set *(int *)0xc000014c = '0'
set *(int *)0xc000014d = '0'
set *(int *)0xc000014e = '0'
set *(int *)0xc000014f = ' '
set *(int *)0xc0000150 = '\0'


load
#b h_vd.c:1453
#disp /x *0xd1700120
#disp /x *0xd1700174
#disp /x *0xd17001c0
