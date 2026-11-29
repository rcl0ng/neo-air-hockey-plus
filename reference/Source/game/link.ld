OUTPUT_ARCH(m68k)
SECTIONS {
 . = 0;
 .header : { *(.header) }
 .text : { *(.text*) *(.rodata*) }
 .data : { *(.data*) }
 . = 0x100000;
 __bss_start = .;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) }
 __bss_end = .;
 ASSERT(__bss_end < 0x10e000, "Too much game RAM")
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
