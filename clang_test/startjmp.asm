BITS 32
section .startjmp
global _startjmp
extern main

_startjmp:
    nop
    nop
    nop
    nop
    nop
    jmp main