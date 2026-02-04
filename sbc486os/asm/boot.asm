BITS 16
ORG 0xE0000

%include "sections.inc"  ; Generated during build

; about FPU
; it needs to be initialized just by fninit
;

; about cache: 
; cache is CD bit in CR0 (bit 30)
; it's set to 1 on reset, so to enable cache, we need to clear it
; BUT there's also NW bit (bit 29) which we need to clear too or else general page fault will occur
;
; and we need to invalidate cache after enabling it

entry:
    ; ---- Real Mode Setup ----
    cli
    %include "init_real.asm"    ; currently inits: FPU
    
    %include "pmode.asm"
    
    ; ---- Protected mode ready ----;

    ; zero out the memory (quickly using 4 bytes writes, 0x00000 - 0x40000). Also clears NMI counter
    mov ecx, 0x10000 ; * 4
    xor eax, eax
    mov edi, 0x00000
    rep stosd
    
    mov esp, 0x3FFF8            ; Stack at top of 256KB RAM

    %include "uart_init.asm"    ; EDX = UART_BASE
    
    lidt [idt_descriptor_rom]
    
    mov byte [edx + THRA], '1'  ; EDX = UART_BASE

    ; init C
    %include "c_entry.asm"
    
    ; cache 
    mov eax, cr0
    and eax , 0x9FFFFFFF ; enable cache, 9 = 1001 
    mov cr0, eax
    wbinvd
    
    jmp kernel_entry     ; Jump to C code

%include "nmi.asm"
%include "interrupts.asm"
%include "gdt.asm"


; --- Fill to near end of ROM ---
times ((128*1024)-16-($-$$)) db 0xFF  ; Fill up to last 16 bytes with 0xFF

; --- Reset vector (top 16 bytes of ROM) ---
reset_vector:
    nop
    nop
    nop
    nop
    db 0xEA                           ; opcode for FAR JMP
    dw entry                          ; offset (entry point)
    dw 0xE000                         ; segment (ROM base)
    
    
    ; fill up to 16 bytes
    times 16-($-reset_vector) db 0xFF ; Fill up to 16 bytes with 0xFF
