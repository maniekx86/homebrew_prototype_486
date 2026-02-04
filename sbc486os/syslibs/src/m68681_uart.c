#include <stdint.h>
#include <stdbool.h>
#include "../include/m68681_uart.h"

void uart_putc(char c) {
    if(c=='\n') {
        while (!(M68681_UART_SRA & 0x08)) {} // Wait for TxEMT
        M68681_UART_THRA = '\r'; // put \r also
    }
    while (!(M68681_UART_SRA & 0x08)) {} // Wait for TxEMT
    M68681_UART_THRA = c;
}

bool uart_txempty() {
    return (M68681_UART_SRA & 0x08);
}

void uart_puts(const char* str) {
    while (*str) {
        uart_putc(*str++);
    }
}


bool uart_available() {
    return (M68681_UART_SRA & 0x01);
}

char uart_getc() {
    while (!(M68681_UART_SRA & 0x01)) {} // Wait for RxRDY
    return M68681_UART_RHRA;
}
