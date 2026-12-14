MEMORY
{
	stage1	:	ORIGIN = 0x00100000,	LENGTH = 0x1000-256 /*4byte 0x55aa55aa 4byte crc? why - 256? must be confirm later. */
	stage2	:	ORIGIN = 0x93F60000,	LENGTH = 0xA0000
}
ENTRY(ResetEntry)
SECTIONS {
	. = ALIGN(4);
	.text :
	{
		cpu/ck/gx3201/gx3201_start.o(.text*)
		/* stage2 calls these, keep them below the extern_cmd buffer at 0x200 */
		cpu/ck/gx3201/gx3201_pll_mini.o(.text.DTO_Config .text.gx_reg_read .text.gx_reg_write)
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
	} > stage1

	. = ALIGN(4);
	.data :
	{
		. = ALIGN(4);
		__commands_begin = .;
		KEEP(*(.data.commands))
		. = ALIGN(4);
		__commands_end = .;
		*(.text*)
		*(.data*)
		*(.rodata*)
	} > stage2

	. = ALIGN(4);
	.bss :
	{
		. = ALIGN(4);
		__bss_start__ = .;
		*(.bss*)
		*(COMMON)
		. = ALIGN(4);
		__bss_end__ = .;
	} > stage2
}

