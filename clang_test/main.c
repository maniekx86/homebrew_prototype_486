#include <stdint.h>

#define UART_BASE 0x00080100UL
#define UART_THRA (UART_BASE + 0x0C)
#define UART_SRA  (UART_BASE + 0x04)

static inline void uart_putc(char c) {
    volatile uint8_t* SRA = (uint8_t*)UART_SRA;
    volatile uint8_t* THRA = (uint8_t*)UART_THRA;
    while (!(*SRA & 0x08)) {}    // Wait for TxEMT
    *THRA = c;
}

void main(void) {
    __asm__("nop; nop; nop;");
    const char *msg = "Hello from protected mode!\r\n";
    while (*msg) uart_putc(*msg++);
    while (1); // Loop forever
}