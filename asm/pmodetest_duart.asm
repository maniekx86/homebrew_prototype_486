bits 16
org 0xE0000

%define MR1A   0x00  ; Mode Register 1A
%define CSRA   0x04  ; Clock Select Reg A
%define SRA    0x04
%define CRA    0x08
%define THRA   0x0C  ; Transmit Holding Reg A
%define ACR    0x10

start:
    ; switch to protected mode
    cli
    mov ax, 0xE000
    mov ds, ax
    mov ss, ax
    mov es, ax
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp dword 0x08:pm_start

.hang:
    jmp .hang

BITS 32
pm_start:
    ; PM start
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov esp, 0x3FFFC  ; top of 256KB RAM



    ; -- UART init, 9600
    mov edx, 0x80100
    mov byte [edx + CRA], 0x30
    mov byte [edx + CRA], 0x20
    mov byte [edx + MR1A], 0x13       ; 8N1, no parity
    mov byte [edx + MR1A], 0x07       ; 
    mov byte [edx + CSRA], 0xBB       ; baud 9600
    mov byte [edx + CRA], 0x05       ; Enable transmitter, reset Tx
    mov byte [edx + THRA], 'A'       ; Send 'A'



    ; hang forever
.hang:
    jmp .hang


align 4
gdt_start:
    dq 0x0
    dq 0x00CF9A000000FFFF  ; Code segment
    dq 0x00CF92000000FFFF  ; Data segment
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start


; --- Fill to near end of ROM ---
times ((128*1024)-16-($-$$)) db 0xFF  ; Fill up to last 16 bytes with 0xFF

; --- Reset vector (top 16 bytes of ROM) ---
reset_vector:
    db 0xEA                           ; opcode for FAR JMP
    dw start                          ; offset (entry point)
    dw 0xE000                         ; segment (ROM base)
    
    
    times (16-7) db 0xFF              ; pad to 16 bytes if needed