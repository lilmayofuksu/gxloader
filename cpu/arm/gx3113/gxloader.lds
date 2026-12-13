ENTRY(stage0_start)
SECTIONS {
	.text : {
		cpu/arm/gx3113/gx3113_start.o(.text*)
			cpu/copy.o(.text*)
			cpu/arm/gx3113/gx3113_pll.o(.text*)
			cpu/arm/gx3113/gx3113_start.o(.rodata*)
			cpu/copy.o(.rodata*)
			cpu/arm/gx3113/gx3113_pll.o(.rodata*)
			cpu/arm/gx3113/gx3113_start.o(.data*)
			cpu/copy.o(.data*)
			cpu/arm/gx3113/gx3113_pll.o(.data*)*(.text)
			*(.text)
			*(.text.*)
			*(.rodata)
			*(.rodata.*)
	}
	.data ALIGN(4): { *(.data)
		__commands_begin = .;
		*(.data.commands)
			__commands_end = .;
	}
	.bss ALIGN(4):  {
		__bss_start__ = .;
		*(.bss)
			*(COMMON)
			*(.stack)
			__bss_end__ = .;
	}
}

