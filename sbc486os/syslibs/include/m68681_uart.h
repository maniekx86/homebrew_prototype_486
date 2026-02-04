#ifndef _M68681_UART_H
#define _M68681_UART_H

#include <stdint.h>
#include <stdbool.h>

#ifndef M68681_UART_BASE
    #define M68681_UART_BASE  0x00080100UL // present also in counter_nmi.h
#endif

// Basic UART registers for channel A
// RS1 - A2, RS2 - A3, RS3 - A4, RS4 - A5 (connected to A7 by mistake)
#define M68681_UART_THRA  *((volatile unsigned char *)(M68681_UART_BASE + 0x0C))
#define M68681_UART_SRA   *((volatile unsigned char *)(M68681_UART_BASE + 0x04))
#define M68681_UART_RHRA  *((volatile unsigned char *)(M68681_UART_BASE + 0x0C))

/// @brief Wait for THRA to be empty and then write c to UART THRA
/// @param c Character to write
void uart_putc(char c);

/// @brief Check if UART transmitter is empty
/// @return 1 = transmitter empty
bool uart_txempty();

/// @brief Print string to UART
/// @param str String to print
void uart_puts(const char* str);


/// @brief Check if there is something in UART buffer
/// @return 1 if yes
bool uart_available();

/// @brief Wait for something to arrive and return char from UART
/// @return Char from UART
char uart_getc();

#endif // _M68681_UART_H