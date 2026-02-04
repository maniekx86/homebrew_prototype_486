#include <stdint.h>
#include <stdbool.h>

#include "../include/ide.h"

// IDE implementation is buggy and without delay between reads
// the IDE glitches when CPU runs at 12 MHz
static void ide_nop_loop() { 
    for(int i=0;i<4;i++) {
        __asm__ volatile ( "nop;" );    
    }
}

static bool ide_wait_drq() {
    uint32_t timeout = counter_nmi_get() + (nmi_count_for_second() * IDE_DRQ_TIMEOUT);
    ide_nop_loop();
    while(1) {
        if(IDE_STATUS & 0b00001000) break;
        ide_nop_loop();
        if(counter_nmi_get()>timeout) return false;
    }

    return true;
}

static bool ide_wait_ready() {
    uint32_t timeout = counter_nmi_get() + (nmi_count_for_second() * IDE_RDY_TIMEOUT);
    ide_nop_loop();
    while(1) {
        if((IDE_STATUS & 0b11000000) == 0b01000000) break;
        ide_nop_loop();
        if(counter_nmi_get()>timeout) return false;
    }
    return true;
}

void ide_reset() {
    ide_nop_loop();
    IDE_STATUS = 0x08;
}


bool ide_identify(uint16_t *buffer) {
    if(!ide_wait_ready()) return false;

    ide_nop_loop();
    IDE_STATUS = 0xEC;

    if(!ide_wait_drq()) return false;

    for(int i = 0; i < 256; i++) {
        buffer[i] = IDE_DATA;
    }

    return true;
}


bool ide_get_drive_name(char *str) { // doesnt require 512 byte buffer
    if(!ide_wait_ready()) return false;

    ide_nop_loop();
    IDE_STATUS = 0xEC;

    if(!ide_wait_drq()) return false;

    uint8_t strpos = 0;
    uint16_t tmpbuf;
    for(int i = 0; i < 256; i++) { // we need to read all 256 words anyway
        tmpbuf = IDE_DATA;
        if(i>=27 && i<27+20) {
            str[strpos] = (tmpbuf >> 8) & 0xFF;
            strpos++;
            str[strpos] = tmpbuf & 0xFF;
            strpos++;
        }
    }
    str[strpos] = '\0';

    return true;
}

bool ide_read_sectors(uint32_t lba, uint16_t *buffer, uint8_t sectors_amount) {
    if(!ide_wait_ready()) return false;

    IDE_SECNUM = sectors_amount;
    ide_nop_loop();
    IDE_LBA0 = lba & 0xFF;
    ide_nop_loop();
    IDE_LBA1 = (lba >> 8) & 0xFF;
    ide_nop_loop();
    IDE_LBA2 = (lba >> 16) & 0xFF;
    ide_nop_loop();
    IDE_LBA3 = (((lba >> 24) & 0xFF) | 0b11100000) & 0b11101111; // LBA, Master
    ide_nop_loop();

    IDE_STATUS = 0x20;

    if(!ide_wait_drq()) return false;

    uint32_t c = 0;

    for(int i = 0; i < sectors_amount; i++) {
        for(int j = 0; j < 256; j++) {
            buffer[c] = IDE_DATA;
            c++;
        }
    }
    return true;
}