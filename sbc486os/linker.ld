ENTRY(main)
OUTPUT_FORMAT("elf32-i386")

MEMORY {
    ROM (rx) : ORIGIN = 0xE0400, LENGTH = 128K - 0x400 - 0x800 - 0x10
#    RAM (rwx) : ORIGIN = 0x00000, LENGTH = 256K - 0x1000
    RAM (rwx) : ORIGIN = 0x00000, LENGTH = 32K
}

SECTIONS {
    .text : {
        *(.text.startup)
        *(.text*)
        *(.rodata*)
    } > ROM

    .data : {
        data_start = .;
        *(.data*)
        data_end = .;
    } > RAM AT > ROM
    data_load = LOADADDR(.data);

    .bss : {
        bss_start = .;
        *(.bss*)
        *(COMMON)
        bss_end = .;
    } > RAM

    /DISCARD/ : {
        *(.eh_frame)
        *(.comment)
    }
}
