bits 16
org 0xE0000

%define UART_SEG   0x8000      ; segment for 0x00800100
%define UART_OFS   0x0100      ; offset for 0x00800100

%define MR1A   UART_OFS+0x00  ; Mode Register 1A
%define CSRA   UART_OFS+0x04  ; Clock Select Reg A (and Status Reg A)
%define SRA    UART_OFS+0x04
%define CRA    UART_OFS+0x08
%define THRA   UART_OFS+0x0C  ; Transmit Holding Reg A
%define ACR    UART_OFS+0x10

start:
    cli
    mov ax, UART_SEG
    mov es, ax

    ; -- Initialize UART for 9600 baud, 8N1 --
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

    ; -- Wait for Tx Ready
.wait_tx_ready:
    mov al, [es:SRA]
    test al, 0x08           ; TxEMT (bit 3)
    jz .wait_tx_ready

    ; -- Send 'A'
    mov al, 'A'
    mov [es:THRA], al

    jmp .wait_tx_ready

.hang:
    jmp .hang

; --- Fill to near end of ROM ---
times ((128*1024)-16-($-$$)) db 0xFF  ; Fill up to last 16 bytes with 0xFF

; --- Reset vector (top 16 bytes of ROM) ---
reset_vector:
    db 0xEA                           ; opcode for FAR JMP
    dw start                          ; offset (entry point)
    dw 0xE000                         ; segment (ROM base)
    
    
    times (16-7) db 0xFF              ; pad to 16 bytes if needed