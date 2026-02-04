#include <stdint.h>
#include "../include/counter_nmi.h"

uint16_t nmi_set_tick_val = 0;

void counter_nmi_set(uint16_t tick_val) {
    // OP3 changes state on every timer overflow
    nmi_set_tick_val = tick_val;
    volatile uint8_t dummy;
    dummy = M68681_UART_STOPCC;

    M68681_UART_ACR = 0b01110000; // might reset other bits!!
    M68681_UART_CTUR = (tick_val >> 8) & 0xFF;
    M68681_UART_CTLR = tick_val & 0xFF;

    dummy = M68681_UART_STARTCC;
    
    // If OP3 is to be used for the timer output, the counter/timer should be programmed for timer mode (ACR[6]=1),
    // the counter/timer preload registers (CTUR and CTLR) initialized, and the start counter command issued before setting
    // OPCR[3:2] = 01.
    M68681_UART_OPCR = 0b00000100; // timer 1 output
}

uint32_t nmi_count_for_second() {
    if (nmi_set_tick_val == 0 || nmi_set_tick_val > NMI_BASE_TICKS_PER_SEC) {
        return 0;
    }

    uint32_t numerator = NMI_BASE_TICKS_PER_SEC + (nmi_set_tick_val / 2);
    return (uint32_t)(numerator / nmi_set_tick_val);
}