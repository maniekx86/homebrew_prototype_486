BITS 16
ORG 0xE0000                           ; ROM mapped at 0xE0000

section .text
    jmp start                         ; Jump to code (entry point)

; --- Code section ---
start:
    cli
    xor ax, ax
    mov dx, ax

    mov edi, 0x00000000               ; RAM address to increment
    mov eax, 0                        ; Initial value

.loop:
    o32 mov eax, [ds:0x0000]      ; o32 = 0x66 prefix, use EAX and 32-bit mem access
    o32 add eax, 1
    o32 mov [ds:0x0000], eax
    jmp .loop

; --- Fill to near end of ROM ---
times ((128*1024)-16-($-$$)) db 0xFF  ; Fill up to last 16 bytes with 0xFF

; --- Reset vector (top 16 bytes of ROM) ---
reset_vector:
    db 0xEA                           ; opcode for FAR JMP
    dw start                          ; offset (entry point)
    dw 0xE000                         ; segment (ROM base)
    
    
    times (16-7) db 0xFF              ; pad to 16 bytes if needed