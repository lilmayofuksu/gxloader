tar jtag jtag://192.168.100.100:8888

#set *0x0030a178 |= 0x7
#set *0x0030a178 |= 0x3
set *0x0030a178 |= 0x1
set *0x0030a178 |= (1<<4)|(1<<5)

load
#b main
#display /i $pc
c
q
