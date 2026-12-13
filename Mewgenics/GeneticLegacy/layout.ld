session = 0x13dac30;
SECTIONS {
    .text : { *(.text*) *(.rodata*) }
    /DISCARD/ : { *(.note*) *(.eh_frame*) *(.comment*) }
}
