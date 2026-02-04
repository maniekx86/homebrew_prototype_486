BITS 16
ORG 0xE0000

section .text


; debug uart
%define UART_SEG   0x8000      ; segment for 0x00800100
%define UART_OFS   0x0100      ; offset for 0x00800100

%define MR1A   UART_OFS+0x00  ; Mode Register 1A
%define CSRA   UART_OFS+0x04  ; Clock Select Reg A (and Status Reg A)
%define SRA    UART_OFS+0x04
%define CRA    UART_OFS+0x08
%define THRA   UART_OFS+0x0C  ; Transmit Holding Reg A
%define ACR    UART_OFS+0x10

%define THRA_ABSOLUTE 0x0080010C

start:
    cli
    mov ax, UART_SEG
    mov es, ax
    mov al, 0x30
    mov [es:CRA], al
    mov al, 0x20
    mov [es:CRA], al
    mov al, 0x13
    mov [es:MR1A], al       ; 8N1, no parity
    mov al, 0x07
    mov [es:MR1A], al       ; MR2A (write again to MR1A)
    mov al, 0xBB            ; Example value for 9600 baud, check your clock!
    mov [es:CSRA], al
    mov al, 0x05            ; Enable transmitter, reset Tx
    mov [es:CRA], al
    
    
.wait_tx_ready:
    mov al, [es:SRA]
    test al, 0x08           ; TxEMT (bit 3)
    jz .wait_tx_ready
    
    ; send 0
    mov al, '0'
    mov [es:THRA], al

    mov ax, 0xE000
    mov ds, ax

    xor ax, ax
    mov ds, ax
    mov ss, ax
    mov sp, 0x7C00                    ; Temporary stack in RAM

    mov al, 'B'
    mov [es:THRA], al


    ; ==== SETUP GDT AT A FIXED ADDRESS ====
    ; We'll place the GDT at 0xE0080 in ROM (ROM is mapped at 0xE0000)
    
    lgdt  [DS:gdt_descriptor] ; Load GDT descriptor

    mov al, 'C'
    mov [es:THRA], al

    ; ==== ENTER PROTECTED MODE ====
    mov eax, cr0
    or  eax, 1
    mov cr0, eax

    ; ==== FAR JMP TO PROTECTED MODE ====
    jmp dword CODE_SEG:protected_mode_entry

; -------------------
; GDT (ROM address 0xE0080, physical 0xE0080)
align 16
gdt_start:

gdt_null:
    dd 0x0
    dd 0x0

gdt_code:
    dw 0xffff    ; limit (16 bits)
    dw 0x0		 ; base (16 bits)
    db 0x0		 ; base (8 bits)
    db 10011010b ; access byte (8 bits from 7 to 0)
    db 11001111b ; flags (bits 7 to 4) + limit (bits 3 to 0) 
    db 0x0		 ; base (8 bits)

gdt_data:
    dw 0xffff
    dw 0x0
    db 0x0
    db 10010010b
    db 11001111b
    db 0x0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start
    dd gdt_start
; -------------------

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start


[BITS 32]
protected_mode_entry:
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov ebp, 0x3FFFC              ; Stack at top of 256KB RAM
    mov esp, ebp

    ; print 'P' by directly addressing the UART
    mov edi, THRA_ABSOLUTE
    mov al, 'P'
    mov [edi], al


    ; ==== JUMP TO C ENTRY POINT AT FIXED ADDRESS ====
    jmp dword 0x000000E0100       ; 0xE0100: where the C code will be linked

.hang:
    jmp .hang

; --- Fill to near end of ROM (leave 16 bytes for reset vector) ---
times ((128*1024)-16-($-$$)) db 0xFF

; --- Reset vector (top 16 bytes of ROM) ---
reset_vector:
    db 0xEA                               ; FAR JMP opcode
    dw start                              ; offset (entry point)
    dw 0xE000                             ; segment (ROM base)
    times (16-7) db 0xFF                  ; pad to 16 bytes