bits 16
org 0xE0000

; UART definitions
%define UART_SEG   0x8000      ; segment for 0x00800100
%define UART_OFS   0x0100      ; offset for 0x00800100

%define MR1A   UART_OFS+0x00  ; Mode Register 1A
%define CSRA   UART_OFS+0x04  ; Clock Select Reg A (and Status Reg A)
%define SRA    UART_OFS+0x04
%define CRA    UART_OFS+0x08
%define THRA   UART_OFS+0x0C  ; Transmit Holding Reg A
%define ACR    UART_OFS+0x10

; Memory test constants
%define RAM_SEG_START  0x0000
%define RAM_SEG_END    0x4000     ; (256KB = 0x40000 bytes, so stop at segment 0x4000)
%define PROGRESS_STEP  0x1000     ; 4KB


start:
    cli


    ; --- UART Init ---


    mov  ax, UART_SEG
    mov  ds, ax
    
    
    mov al, 0x30
    mov [ds:CRA], al
    mov al, 0x20
    mov [ds:CRA], al

    mov  al, 0x13
    mov  [ds:MR1A], al
    mov  al, 0x07
    mov  [ds:MR1A], al
    mov  al, 0xBB
    mov  [ds:CSRA], al
    mov  al, 0x05
    mov  [ds:CRA], al


.wait_txemt0:
    mov al, [ds:SRA]
    test al, 0x08
    jz .wait_txemt0
    mov al, 'S'
    mov [ds:THRA], al

; --- First Pass: Write 0x55 / 0xAA ---
    mov cx, RAM_SEG_START
write_segments:
    mov ax, cx
    mov es, ax
    xor di, di
    xor si, si

write_loop:
    test di, 1
    jz write_55
    mov al, 0xAA
    jmp store_data
write_55:
    mov al, 0x55
store_data:
    mov [es:di], al

    ; Show progress
    inc si
    cmp si, PROGRESS_STEP
    jb skip_progress_write
    xor si, si
.wait_txemt_write:
    mov al, [ds:SRA]
    test al, 0x08
    jz .wait_txemt_write
    mov al, '#'
    mov [ds:THRA], al
skip_progress_write:

    inc di
    jnz write_loop

    add cx, 0x1000
    cmp cx, RAM_SEG_END
    jb write_segments

    ; --- Second Pass: Verify ---
    mov cx, RAM_SEG_START
verify_segments:
    mov ax, cx
    mov es, ax
    xor di, di
    xor si, si

verify_loop:
    test di, 1
    jz expect_55
    mov bl, 0xAA
    jmp do_compare
expect_55:
    mov bl, 0x55
do_compare:
    mov al, [es:di]
    cmp al, bl
    jne memtest_fail

    ; Show progress
    inc si
    cmp si, PROGRESS_STEP
    jb skip_progress_verify
    xor si, si
.wait_txemt_verify:
    mov al, [ds:SRA]
    test al, 0x08
    jz .wait_txemt_verify
    mov al, '.'
    mov [ds:THRA], al
skip_progress_verify:

    inc di
    jnz verify_loop

    add cx, 0x1000
    cmp cx, RAM_SEG_END
    jb verify_segments

    ; --- PASS ---
.wait_txemt_pass:
    mov al, [ds:SRA]
    test al, 0x08
    jz .wait_txemt_pass
    mov al, 'P'
    mov [ds:THRA], al
    jmp $

memtest_fail:
    ; --- FAIL ---
.wait_txemt_fail:
    mov al, [ds:SRA]
    test al, 0x08
    jz .wait_txemt_fail
    mov al, 'E'
    mov [ds:THRA], al
    jmp $

; --- Fill to near end of ROM ---
times ((128*1024)-16-($-$$)) db 0xFF  ; Fill up to last 16 bytes with 0xFF

; --- Reset vector (top 16 bytes of ROM) ---
reset_vector:
    db 0xEA                           ; opcode for FAR JMP
    dw start                          ; offset (entry point)
    dw 0xE000                         ; segment (ROM base)
    
    
    times (16-7) db 0xFF              ; pad to 16 bytes if needed