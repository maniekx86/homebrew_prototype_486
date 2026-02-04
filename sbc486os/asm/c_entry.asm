    ; Copy .data section
    mov esi, data_load
    mov edi, data_start
    mov ecx, data_end - data_start
    cmp ecx, 0
    je .no_data
    rep movsb

    ; EDX should be UART_BASE
    mov byte [edx + THRA], '2'

.no_data:
    ; Zero .bss section
    mov edi, bss_start
    mov ecx, bss_end - bss_start
    cmp ecx, 0
    je .no_bss
    xor eax, eax
    rep stosb

    mov byte [edx + THRA], '3' 

.no_bss:

