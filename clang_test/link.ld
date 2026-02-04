SECTIONS {
    . = 0xE0100; 
    .text : {
        *(.startjmp)      /* Our jump at the start */
        *(.text*)           /* All other code after */
    }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) }
}
ENTRY(_startjmp)