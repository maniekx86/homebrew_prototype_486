#ifndef _I8255_H
#define _I8255_H

#include <stdint.h>

#define IO8255_BASE   0x00080000UL 


#define IO8255_REG_PORTA    *((volatile unsigned char *)(IO8255_BASE + 0x0C))
#define IO8255_REG_PORTB    *((volatile unsigned char *)(IO8255_BASE + 0x04))
#define IO8255_REG_PORTC    *((volatile unsigned char *)(IO8255_BASE + 0x08))
#define IO8255_REG_CTRL     *((volatile unsigned char *)(IO8255_BASE + 0x0C))

#define IO8255_PORTA_OUT 0b00000000
#define IO8255_PORTA_IN  0b00010000

#define IO8255_PORTB_OUT 0b00000000
#define IO8255_PORTB_IN  0b00000010

#define IO8255_PORTC_OUT 0b00000000
#define IO8255_PORTC_IN  0b00001001

#define IO8255_PORTA 0
#define IO8255_PORTB 1
#define IO8255_PORTC 2


void io8255_set_config(uint8_t config);

void io8255_set_port(uint8_t port, uint8_t data);

uint8_t io8255_get_port(uint8_t port);

#endif // _I8255_H