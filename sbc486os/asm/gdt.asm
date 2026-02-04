    align 4
    gdt_start:
        dq 0x0
        dq 0x00CF9A000000FFFF  ; Code segment
        dq 0x00CF92000000FFFF  ; Data segment
    gdt_end:

    gdt_descriptor:
        dw gdt_end - gdt_start - 1
        dd gdt_start


