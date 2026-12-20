ENTRY(_start)
SECTIONS {
 . = 0x02000000;
 .text : { KEEP(*(.text.start)) *(.text*) *(.rodata*) . = ALIGN(4); }
 . = 0x01c11000;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) . = ALIGN(4); }
 /DISCARD/ : { *(.comment) *(.note*) }
}
