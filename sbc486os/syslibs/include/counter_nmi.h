#ifndef _COUNTER_NMI_H
#define _COUNTER_NMI_H

#include <stdint.h>

#ifndef M68681_UART_BASE
    #define M68681_UART_BASE  0x00080100UL // present also in m68681_uart.h
#endif

#define M68681_UART_ACR     *((volatile unsigned char *)(M68681_UART_BASE + 0x10))
#define M68681_UART_CTUR    *((volatile unsigned char *)(M68681_UART_BASE + 0x18)) 
#define M68681_UART_CTLR    *((volatile unsigned char *)(M68681_UART_BASE + 0x1C))
#define M68681_UART_ISR     *((volatile unsigned char *)(M68681_UART_BASE + 0x14))
#define M68681_UART_STARTCC *((volatile unsigned char *)(M68681_UART_BASE + 0x98)) // RS4 IS FOR MISTAKE CONNECTED TO A7!!!
#define M68681_UART_STOPCC  *((volatile unsigned char *)(M68681_UART_BASE + 0x9C))
#define M68681_UART_OPCR    *((volatile unsigned char *)(M68681_UART_BASE + 0x94))

#define COUNTER_NMI_CNT     *((volatile uint32_t *)(0x0003FFFCUL)) // NMI counter

#define NMI_BASE_TICKS_PER_SEC  (230400U / 2U)

// 230400 / 100 = 2304 / 2 = 1152, 100 Hz
#define COUNTER_NMI_TICK_10Hz   11520
#define COUNTER_NMI_TICK_50Hz   2304 
#define COUNTER_NMI_TICK_100Hz  1152 
#define COUNTER_NMI_TICK_200Hz  576
#define COUNTER_NMI_TICK_400Hz  228
#define COUNTER_NMI_TICK_800Hz  144

extern uint16_t nmi_set_tick_val; // globally used for nmi_count_for_second()

/// @brief Set up NMI to tick COUNTER_NMI_CNT after M68681 counts tick_val/2.
/// @param tick_val Count, see COUNTER_NMI_TICK_ defs
void counter_nmi_set(uint16_t tick_val);

/// @brief Get how many NMI occurs per second at currently set tick_val
/// @return NMI counts per second
uint32_t nmi_count_for_second();

/// @brief Current NMI count
/// @return NMI count
static inline uint32_t counter_nmi_get() {
    return COUNTER_NMI_CNT;
}


#endif // _COUNTER_NMI_H