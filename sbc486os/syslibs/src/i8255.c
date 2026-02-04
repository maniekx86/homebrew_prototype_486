#include "../include/i8255.h"

void io8255_set_config(uint8_t config) {
    IO8255_REG_CTRL = 0b10000000 | config;
}

void io8255_set_port(uint8_t port, uint8_t data) {
    switch(port) {
        case IO8255_PORTA:
            IO8255_REG_PORTA = data;
            break;
        case IO8255_PORTB:
            IO8255_REG_PORTB = data;
            break;
        case IO8255_PORTC:
            IO8255_REG_PORTC = data;
            break;
        default:
            break;
    }
}

uint8_t io8255_get_port(uint8_t port) {
    switch(port) {
        case IO8255_PORTA:
            return IO8255_REG_PORTA;
        case IO8255_PORTB:
            return IO8255_REG_PORTB;
        case IO8255_PORTC:
            return IO8255_REG_PORTC;
        default:
            return 0;
    }
}
