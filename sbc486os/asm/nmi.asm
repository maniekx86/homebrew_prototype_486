nmi_counter equ 0x0003FFFC

nmi_handler:
    inc dword [nmi_counter]  ; RAM access is allowed
    iret
