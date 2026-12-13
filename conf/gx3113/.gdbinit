##############################################################################
#  						   CONFIDENTIAL								
#        Hangzhou GuoXin Science and Technology Co., Ltd.             
#                   (C)2007-2008, All right reserved
##############################################################################
# File Name : .gdbinit
# Author    : LINJJ
# Project   : API
# Type      : GDB Debug Script
##############################################################################
# Purpose   : Invoking gdb will then start the simulator and load ELF into it. 
# 			  You should start gdb using a command like `ckcore-elf-gdb *.elf'.
#             This Script file is used for Ckcore.
##############################################################################
# Release History:
# VERSION      Date          AUTHOR         Description
#   0.1      2008.04.08    	  Linjj          Creation
# 
##############################################################################
# Notation:
#       
##############################################################################

target remote 192.168.100.100:2331

################################################
# SET CHIP TYPE CONFIG
################################################
set $GX3110_MPW_DOT13_BOARD             =   0
set $GX3110_MPW_DOT12_BOARD             =   0
set $GX3110_NRE_DOT12_BOARD             =   1

################################################
# SET PLL CONFIG
################################################
# PLL MULTIPLE CONFIG
set $PLLDTO_CLOCK_FREQ_390MHZ           =   0
set $PLLDTO_CLOCK_FREQ_396MHZ           =   1
set $PLLDTO_CLOCK_FREQ_402MHZ           =   0
set $PLLDTO_CLOCK_FREQ_408MHZ           =   0

# XTAL CHOISE 
set $XTAL_CLOCK_FREQ_4MHZ               =   0
set $XTAL_CLOCK_FREQ_8MHZ               =   0
set $XTAL_CLOCK_FREQ_13DOT5MHZ          =   0
set $XTAL_CLOCK_FREQ_16MHZ              =   0
set $XTAL_CLOCK_FREQ_27MHZ              =   1

# CPU CLOCK CHOISE
set $CPU_CLOCK_FREQ_108MHZ              =   0
set $CPU_CLOCK_FREQ_120MHZ              =   0
set $CPU_CLOCK_FREQ_216MHZ              =   1
set $CPU_CLOCK_FREQ_264MHZ              =   0
set $CPU_CLOCK_FREQ_300MHZ              =   0

# DDR SDRAM CLOCK CHOISE
set $RAM_CLOCK_FREQ_108MHZ              =   0
set $RAM_CLOCK_FREQ_120MHZ              =   0
set $RAM_CLOCK_FREQ_141MHZ              =   0
set $RAM_CLOCK_FREQ_144MHZ              =   0
set $RAM_CLOCK_FREQ_147MHZ              =   0
set $RAM_CLOCK_FREQ_150MHZ              =   0
set $RAM_CLOCK_FREQ_153MHZ              =   0
set $RAM_CLOCK_FREQ_156MHZ              =   0
set $RAM_CLOCK_FREQ_159MHZ              =   0
set $RAM_CLOCK_FREQ_162MHZ              =   1
set $RAM_CLOCK_FREQ_165MHZ              =   0
set $RAM_CLOCK_FREQ_168MHZ              =   0
set $RAM_CLOCK_FREQ_171MHZ              =   0
set $RAM_CLOCK_FREQ_174MHZ              =   0
set $RAM_CLOCK_FREQ_177MHZ              =   0

# DVE CLOCK CHOISE 
set $VPU_CLOCK_FREQ_27MHZ               =   1
set $VPU_CLOCK_FREQ_108MHZ              =   0

################################################
# SDRAM CONFIG (INCLUDE SIZE / PHRASE.)
################################################
# TYPE CHOISE
set $CHOISE_CONFIG_SDR    		=   0
set $CHOISE_CONFIG_DDR    		=   1

# SDR/DDR HAD TWO CHIP
set $DRAM_HAD_TWO                       =   0

# PING PANG CHOISE
set $CHOISE_CLOSE_PINGPANG    		=   1

# SDR/DDR SIZE CONFIG 
set $DRAM_16M_BIT   			=   0
set $DRAM_64M_BIT   			=   0
set $DRAM_128M_BIT  			=   0
set $DRAM_256M_BIT  			=   1
set $DRAM_512M_BIT  			=   0
set $DRAM_1024M_BIT  			=   0

################################################
set $CLKEN_USB_OPEN                     =   1
set $CLKEN_NET_OPEN                     =   1

################################################

source gdbconfig

jtagstart

#32M总内存 分配1段帧存共13M 
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '1'
#set *(int *)0xc0000131 = '9'
#set *(int *)0xc0000132 = 'M'
#set *(int *)0xc0000133 = '@'
#set *(int *)0xc0000134 = '0'
#set *(int *)0xc0000135 = 'x'
#set *(int *)0xc0000136 = 'c'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = '0'
#set *(int *)0xc000013e = ' '
#set *(int *)0xc000013f = 'g'
#set *(int *)0xc0000140 = 'x'
#set *(int *)0xc0000141 = 'm'
#set *(int *)0xc0000142 = 'e'
#set *(int *)0xc0000143 = 'm'
#set *(int *)0xc0000144 = '='
#set *(int *)0xc0000145 = '3'
#set *(int *)0xc0000146 = '2'
#set *(int *)0xc0000147 = 'M'
#set *(int *)0xc0000148 = ' '
#set *(int *)0xc0000149 = '\0'

#---------------------------------------------

#64M总内存 分配1段帧存共13M
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '5'
#set *(int *)0xc0000131 = '1'
#set *(int *)0xc0000132 = 'M'
#set *(int *)0xc0000133 = '@'
#set *(int *)0xc0000134 = '0'
#set *(int *)0xc0000135 = 'x'
#set *(int *)0xc0000136 = 'c'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = '0'
#set *(int *)0xc000013e = ' '
#set *(int *)0xc000013f = 'g'
#set *(int *)0xc0000140 = 'x'
#set *(int *)0xc0000141 = 'm'
#set *(int *)0xc0000142 = 'e'
#set *(int *)0xc0000143 = 'm'
#set *(int *)0xc0000144 = '='
#set *(int *)0xc0000145 = '6'
#set *(int *)0xc0000146 = '4'
#set *(int *)0xc0000147 = 'M'
#set *(int *)0xc0000148 = ' '
#set *(int *)0xc0000149 = '\0'

#-----------------------------------------------

#32M总内存 分配4段帧存共13M
set *(int *)0xc000012c = 'm'
set *(int *)0xc000012d = 'e'
set *(int *)0xc000012e = 'm'
set *(int *)0xc000012f = '='
set *(int *)0xc0000130 = '5'
set *(int *)0xc0000131 = 'M'
set *(int *)0xc0000132 = '@'
set *(int *)0xc0000133 = '0'
set *(int *)0xc0000134 = 'x'
set *(int *)0xc0000135 = 'c'
set *(int *)0xc0000136 = '0'
set *(int *)0xc0000137 = '0'
set *(int *)0xc0000138 = '0'
set *(int *)0xc0000139 = '0'
set *(int *)0xc000013a = '0'
set *(int *)0xc000013b = '0'
set *(int *)0xc000013c = '0'
set *(int *)0xc000013d = ','
set *(int *)0xc000013e = '5'
set *(int *)0xc000013f = 'M'
set *(int *)0xc0000140 = '@'
set *(int *)0xc0000141 = '0'
set *(int *)0xc0000142 = 'x'
set *(int *)0xc0000143 = 'c'
set *(int *)0xc0000144 = '0'
set *(int *)0xc0000145 = '8'
set *(int *)0xc0000146 = '0'
set *(int *)0xc0000147 = '0'
set *(int *)0xc0000148 = '0'
set *(int *)0xc0000149 = '0'
set *(int *)0xc000014a = '0'
set *(int *)0xc000014b = ','
set *(int *)0xc000014c = '0'
set *(int *)0xc000014d = '@'
set *(int *)0xc000014e = '0'
set *(int *)0xc000014f = 'x'
set *(int *)0xc0000150 = 'c'
set *(int *)0xc0000151 = '1'
set *(int *)0xc0000152 = '0'
set *(int *)0xc0000153 = '0'
set *(int *)0xc0000154 = '0'
set *(int *)0xc0000155 = '0'
set *(int *)0xc0000156 = '0'
set *(int *)0xc0000157 = '0'
set *(int *)0xc0000158 = ','
set *(int *)0xc0000159 = '9'
set *(int *)0xc000015a = 'M'
set *(int *)0xc000015b = '@'
set *(int *)0xc000015c = '0'
set *(int *)0xc000015d = 'x'
set *(int *)0xc000015e = 'c'
set *(int *)0xc000015f = '1'
set *(int *)0xc0000160 = '4'
set *(int *)0xc0000161 = '0'
set *(int *)0xc0000162 = '0'
set *(int *)0xc0000163 = '0'
set *(int *)0xc0000164 = '0'
set *(int *)0xc0000165 = '0'
set *(int *)0xc0000166 = ' '
set *(int *)0xc0000167 = 'g'
set *(int *)0xc0000168 = 'x'
set *(int *)0xc0000169 = 'm'
set *(int *)0xc000016a = 'e'
set *(int *)0xc000016b = 'm'
set *(int *)0xc000016c = '='
set *(int *)0xc000016d = '3'
set *(int *)0xc000016e = '2'
set *(int *)0xc000016f = 'M'
set *(int *)0xc0000170 = ' '
set *(int *)0xc0000171 = '\0'

#-----------------------------------------------

#64M总内存 分配4段帧存共13M
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '1'
#set *(int *)0xc0000131 = '3'
#set *(int *)0xc0000132 = 'M'
#set *(int *)0xc0000133 = '@'
#set *(int *)0xc0000134 = '0'
#set *(int *)0xc0000135 = 'x'
#set *(int *)0xc0000136 = 'c'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = '0'
#set *(int *)0xc000013e = ','
#set *(int *)0xc000013f = '1'
#set *(int *)0xc0000140 = '3'
#set *(int *)0xc0000141 = 'M'
#set *(int *)0xc0000142 = '@'
#set *(int *)0xc0000143 = '0'
#set *(int *)0xc0000144 = 'x'
#set *(int *)0xc0000145 = 'c'
#set *(int *)0xc0000146 = '1'
#set *(int *)0xc0000147 = '0'
#set *(int *)0xc0000148 = '0'
#set *(int *)0xc0000149 = '0'
#set *(int *)0xc000014a = '0'
#set *(int *)0xc000014b = '0'
#set *(int *)0xc000014c = '0'
#set *(int *)0xc000014d = ','
#set *(int *)0xc000014e = '0'
#set *(int *)0xc000014f = '@'
#set *(int *)0xc0000150 = '0'
#set *(int *)0xc0000151 = 'x'
#set *(int *)0xc0000152 = 'c'
#set *(int *)0xc0000153 = '2'
#set *(int *)0xc0000154 = '0'
#set *(int *)0xc0000155 = '0'
#set *(int *)0xc0000156 = '0'
#set *(int *)0xc0000157 = '0'
#set *(int *)0xc0000158 = '0'
#set *(int *)0xc0000159 = '0'
#set *(int *)0xc000015a = ','
#set *(int *)0xc000015b = '2'
#set *(int *)0xc000015c = '5'
#set *(int *)0xc000015d = 'M'
#set *(int *)0xc000015e = '@'
#set *(int *)0xc000015f = '0'
#set *(int *)0xc0000160 = 'x'
#set *(int *)0xc0000161 = 'c'
#set *(int *)0xc0000162 = '2'
#set *(int *)0xc0000163 = '4'
#set *(int *)0xc0000164 = '0'
#set *(int *)0xc0000165 = '0'
#set *(int *)0xc0000166 = '0'
#set *(int *)0xc0000167 = '0'
#set *(int *)0xc0000168 = '0'
#set *(int *)0xc0000169 = ' '
#set *(int *)0xc000016a = 'g'
#set *(int *)0xc000016b = 'x'
#set *(int *)0xc000016c = 'm'
#set *(int *)0xc000016d = 'e'
#set *(int *)0xc000016e = 'm'
#set *(int *)0xc000016f = '='
#set *(int *)0xc0000170 = '6'
#set *(int *)0xc0000171 = '4'
#set *(int *)0xc0000171 = 'M'
#set *(int *)0xc0000171 = ' '
#set *(int *)0xc0000171 = '\0'

#------------------------------------

#32M总内存 分配1段帧存共5M 
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '2'
#set *(int *)0xc0000131 = '7'
#set *(int *)0xc0000132 = 'M'
#set *(int *)0xc0000133 = '@'
#set *(int *)0xc0000134 = '0'
#set *(int *)0xc0000135 = 'x'
#set *(int *)0xc0000136 = 'c'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = '0'
#set *(int *)0xc000013e = ' '
#set *(int *)0xc000013f = 'g'
#set *(int *)0xc0000140 = 'x'
#set *(int *)0xc0000141 = 'm'
#set *(int *)0xc0000142 = 'e'
#set *(int *)0xc0000143 = 'm'
#set *(int *)0xc0000144 = '='
#set *(int *)0xc0000145 = '3'
#set *(int *)0xc0000146 = '2'
#set *(int *)0xc0000147 = 'M'
#set *(int *)0xc0000148 = ' '
#set *(int *)0xc0000149 = '\0'

#---------------------------------------------

#64M总内存 分配1段帧存共5M
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '5'
#set *(int *)0xc0000131 = '9'
#set *(int *)0xc0000132 = 'M'
#set *(int *)0xc0000133 = '@'
#set *(int *)0xc0000134 = '0'
#set *(int *)0xc0000135 = 'x'
#set *(int *)0xc0000136 = 'c'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = '0'
#set *(int *)0xc000013e = ' '
#set *(int *)0xc000013f = 'g'
#set *(int *)0xc0000140 = 'x'
#set *(int *)0xc0000141 = 'm'
#set *(int *)0xc0000142 = 'e'
#set *(int *)0xc0000143 = 'm'
#set *(int *)0xc0000144 = '='
#set *(int *)0xc0000145 = '6'
#set *(int *)0xc0000146 = '4'
#set *(int *)0xc0000147 = 'M'
#set *(int *)0xc0000148 = ' '
#set *(int *)0xc0000149 = '\0'

#-----------------------------------------------

#32M总内存 分配4段帧存共5M
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '7'
#set *(int *)0xc0000131 = 'M'
#set *(int *)0xc0000132 = '@'
#set *(int *)0xc0000133 = '0'
#set *(int *)0xc0000134 = 'x'
#set *(int *)0xc0000135 = 'c'
#set *(int *)0xc0000136 = '0'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = ','
#set *(int *)0xc000013e = '7'
#set *(int *)0xc000013f = 'M'
#set *(int *)0xc0000140 = '@'
#set *(int *)0xc0000141 = '0'
#set *(int *)0xc0000142 = 'x'
#set *(int *)0xc0000143 = 'c'
#set *(int *)0xc0000144 = '0'
#set *(int *)0xc0000145 = '8'
#set *(int *)0xc0000146 = '0'
#set *(int *)0xc0000147 = '0'
#set *(int *)0xc0000148 = '0'
#set *(int *)0xc0000149 = '0'
#set *(int *)0xc000014a = '0'
#set *(int *)0xc000014b = ','
#set *(int *)0xc000014c = '0'
#set *(int *)0xc000014d = '@'
#set *(int *)0xc000014e = '0'
#set *(int *)0xc000014f = 'x'
#set *(int *)0xc0000150 = 'c'
#set *(int *)0xc0000151 = '1'
#set *(int *)0xc0000152 = '0'
#set *(int *)0xc0000153 = '0'
#set *(int *)0xc0000154 = '0'
#set *(int *)0xc0000155 = '0'
#set *(int *)0xc0000156 = '0'
#set *(int *)0xc0000157 = '0'
#set *(int *)0xc0000158 = ','
#set *(int *)0xc0000159 = '1'
#set *(int *)0xc000015a = '3'
#set *(int *)0xc000015b = 'M'
#set *(int *)0xc000015c = '@'
#set *(int *)0xc000015d = '0'
#set *(int *)0xc000015e = 'x'
#set *(int *)0xc000015f = 'c'
#set *(int *)0xc0000160 = '1'
#set *(int *)0xc0000161 = '2'
#set *(int *)0xc0000162 = '0'
#set *(int *)0xc0000163 = '0'
#set *(int *)0xc0000164 = '0'
#set *(int *)0xc0000165 = '0'
#set *(int *)0xc0000166 = '0'
#set *(int *)0xc0000167 = ' '
#set *(int *)0xc0000168 = 'g'
#set *(int *)0xc0000169 = 'x'
#set *(int *)0xc000016a = 'm'
#set *(int *)0xc000016b = 'e'
#set *(int *)0xc000016c = 'm'
#set *(int *)0xc000016d = '='
#set *(int *)0xc000016e = '3'
#set *(int *)0xc000016f = '2'
#set *(int *)0xc0000170 = 'M'
#set *(int *)0xc0000171 = ' '
#set *(int *)0xc0000172 = '\0'

#-----------------------------------------------

#64M总内存 分配4段帧存共5M
#set *(int *)0xc000012c = 'm'
#set *(int *)0xc000012d = 'e'
#set *(int *)0xc000012e = 'm'
#set *(int *)0xc000012f = '='
#set *(int *)0xc0000130 = '1'
#set *(int *)0xc0000131 = '5'
#set *(int *)0xc0000132 = 'M'
#set *(int *)0xc0000133 = '@'
#set *(int *)0xc0000134 = '0'
#set *(int *)0xc0000135 = 'x'
#set *(int *)0xc0000136 = 'c'
#set *(int *)0xc0000137 = '0'
#set *(int *)0xc0000138 = '0'
#set *(int *)0xc0000139 = '0'
#set *(int *)0xc000013a = '0'
#set *(int *)0xc000013b = '0'
#set *(int *)0xc000013c = '0'
#set *(int *)0xc000013d = '0'
#set *(int *)0xc000013e = ','
#set *(int *)0xc000013f = '1'
#set *(int *)0xc0000140 = '5'
#set *(int *)0xc0000141 = 'M'
#set *(int *)0xc0000142 = '@'
#set *(int *)0xc0000143 = '0'
#set *(int *)0xc0000144 = 'x'
#set *(int *)0xc0000145 = 'c'
#set *(int *)0xc0000146 = '1'
#set *(int *)0xc0000147 = '0'
#set *(int *)0xc0000148 = '0'
#set *(int *)0xc0000149 = '0'
#set *(int *)0xc000014a = '0'
#set *(int *)0xc000014b = '0'
#set *(int *)0xc000014c = '0'
#set *(int *)0xc000014d = ','
#set *(int *)0xc000014e = '0'
#set *(int *)0xc000014f = '@'
#set *(int *)0xc0000150 = '0'
#set *(int *)0xc0000151 = 'x'
#set *(int *)0xc0000152 = 'c'
#set *(int *)0xc0000153 = '2'
#set *(int *)0xc0000154 = '0'
#set *(int *)0xc0000155 = '0'
#set *(int *)0xc0000156 = '0'
#set *(int *)0xc0000157 = '0'
#set *(int *)0xc0000158 = '0'
#set *(int *)0xc0000159 = '0'
#set *(int *)0xc000015a = ','
#set *(int *)0xc000015b = '2'
#set *(int *)0xc000015c = '9'
#set *(int *)0xc000015d = 'M'
#set *(int *)0xc000015e = '@'
#set *(int *)0xc000015f = '0'
#set *(int *)0xc0000160 = 'x'
#set *(int *)0xc0000161 = 'c'
#set *(int *)0xc0000162 = '2'
#set *(int *)0xc0000163 = '2'
#set *(int *)0xc0000164 = '0'
#set *(int *)0xc0000165 = '0'
#set *(int *)0xc0000166 = '0'
#set *(int *)0xc0000167 = '0'
#set *(int *)0xc0000168 = '0'
#set *(int *)0xc0000169 = ' '
#set *(int *)0xc000016a = 'g'
#set *(int *)0xc000016b = 'x'
#set *(int *)0xc000016c = 'm'
#set *(int *)0xc000016d = 'e'
#set *(int *)0xc000016e = 'm'
#set *(int *)0xc000016f = '='
#set *(int *)0xc0000170 = '6'
#set *(int *)0xc0000171 = '4'
#set *(int *)0xc0000171 = 'M'
#set *(int *)0xc0000171 = ' '
#set *(int *)0xc0000171 = '\0'
