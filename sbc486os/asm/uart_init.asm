%define UART_BASE 0x00080100
%define MR1A      0x00  ; Mode Register 1A
%define CSRA      0x04  ; Clock Select Reg A
%define SRA       0x04
%define CRA       0x08
%define THRA      0x0C  ; Transmit Holding Reg A
%define ACR       0x10


    ; -- UART init, 38400
    mov edx, UART_BASE
    mov byte [edx + CRA],  0x30       ; reset
    mov byte [edx + CRA],  0x20
    mov byte [edx + ACR],  0x00       ; 2 set of baud rates (bit 7 set to 0)
    mov byte [edx + MR1A], 0x13       ; 8N1, no parity
    mov byte [edx + MR1A], 0x07       ; 
    mov byte [edx + CSRA], 0xCC       ; baud 38400 RX TX, 0xBB for 9600
    mov byte [edx + CRA],  0x05       ; Enable transmitter, reset Tx
    mov byte [edx + THRA], '0'        ; Send '0'

