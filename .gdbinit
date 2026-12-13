tar jtag jtag://192.168.100.100:8888

#set $cr18=1
#set $cr18=0x7d

load

#restore download_c6.bin binary 0x90000000
#restore download.bin binary 0x91000000
