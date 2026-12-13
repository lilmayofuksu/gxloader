MEMORY
{
	sdram	:	ORIGIN = 0x92880000,	LENGTH = 0x100000
}
ENTRY(ResetEntry)
SECTIONS {
	. = ALIGN(4);
	.data :
	{
		cpu/ck/gx3201/gx3201_start.o(.text*)
		cpu/ck/gx3201/gx3201_pll_mini.o(.text*)
		cpu/ck/gx3201/gx3201_sdram.o(.text*)
		cpu/copy.o(.text*)
		cpu/ck/gx3201/gx3201_start.o(.rodata*)
		cpu/ck/gx3201/gx3201_pll_mini.o(.rodata*)
		cpu/ck/gx3201/gx3201_sdram.o(.rodata*)
		cpu/copy.o(.rodata*)
		cpu/ck/gx3201/gx3201_start.o(.data*)
		cpu/ck/gx3201/gx3201_pll_mini.o(.data*)
		cpu/ck/gx3201/gx3201_sdram.o(.data*)
		cpu/copy.o(.data*)
		*(.sram*)
		*(.reset_patch)
		. = ALIGN(4);
		__commands_begin = .;
		*(.data.commands)
		. = ALIGN(4);
		__commands_end = .;
		*(.text*)
		*(.data*)
		*(.rodata*)
		. = ALIGN(4);
		__bss_start__ = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		__bss_end__ = .;
	} > sdram
}

