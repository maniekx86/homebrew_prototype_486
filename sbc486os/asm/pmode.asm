pm_mode_setup:

    mov ax, 0xE000
    mov ds, ax
    mov ss, ax
    mov es, ax
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp dword 0x08:pm_start

BITS 32
pm_start:
    mov ax, 0x10         ; Data segment selector
    mov ds, ax
    mov es, ax
    mov ss, ax
