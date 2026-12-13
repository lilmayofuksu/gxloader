ENTRY(stage0_start)
SECTIONS {
    . = ALIGN(4);
    .text : {
            cpu/arm/gx3200/gx3200_start.o(.text*)
            cpu/copy.o(.text*)
            cpu/arm/gx3200/gx3200_pll.o(.text*)
            cpu/arm/gx3200/gx3200_start.o(.rodata*)
            cpu/copy.o(.rodata*)
            cpu/arm/gx3200/gx3200_pll.o(.rodata*)
            cpu/arm/gx3200/gx3200_start.o(.data*)
            cpu/copy.o(.data*)
            cpu/arm/gx3200/gx3200_pll.o(.data*)*(.text)
            *(.text.*)
            *(.rodata)
            *(.rodata.*)
    }
    . = ALIGN(4);
    .data :
    {
        *(.data)
        __commands_begin = .;
        *(.data.commands)
            __commands_end = .;
    }
    . = ALIGN(4);
    .bss :
    {
        __bss_start__ = .;
        *(.bss)
            *(COMMON)
            *(.stack)
            __bss_end__ = .;
    }
}

