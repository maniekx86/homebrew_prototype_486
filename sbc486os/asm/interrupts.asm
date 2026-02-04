align 8
idt_start_rom:
    times 2*8 db 0       ; Vectors 0-1: unused
    ; NMI entry (vector 2):
    ; Calculate physical address of nmi_handler (ROM starts at 0xE0000)
    dw (nmi_handler - $$ + 0xE0000) & 0xFFFF    ; Low offset
    dw 0x08                                     ; Code selector
    db 0x00                                     ; Unused
    db 0x8E                                     ; Attributes (Present=1, 32-bit)
    dw ((nmi_handler - $$ + 0xE0000) >> 16) & 0xFFFF ; High offset
    times 16*8 db 0         ; Rest unused
idt_end_rom:

; --- IDT Descriptor (ROM) ---
idt_descriptor_rom:
    dw idt_end_rom - idt_start_rom - 1
    dd idt_start_rom - $$ + 0xE0000    ; Physical address of ROM IDT
