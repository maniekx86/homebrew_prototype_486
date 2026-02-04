SECTIONS
{
    /* Start linking at 0x8000 */
    . = 0x8000;

    /* Code (text) section */
    .text :
    {
        
        *(.text.startup.main)
        *(.text.*)
    }

    /* Read-only data (rodata) */
    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
    }

    /* Data (data) section */
    .data :
    {
        *(.data)
        *(.data.*)
    }

    /* BSS (uninitialized data) */
    .bss :
    {
        *(.bss)
        *(COMMON)
    }
}