#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <m68681_uart.h>
#include <counter_nmi.h>
#include <printf.h>
#include <ide.h>
#include <tvga.h>
#include <fat16.h>

uint16_t ide_buffer[256];
uint8_t* ide_buffer8 = (uint8_t*)ide_buffer;

void hex_dump(uint8_t *buffer, uint32_t size) {
    // Hex dump in format:
    // | HEX                                     | ASCII
    // | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 | ................
    for (uint32_t i = 0; i < size; i += 16) {
        // Print hex
        for (uint32_t j = 0; j < 16; j++) {
            if (i + j < size) {
                printf("%02X ", buffer[i + j]);
            } else {
                printf("   ");
            }
        }
        printf(" ");

        // Print ASCII
        for (uint32_t j = 0; j < 16; j++) {
            if (i + j < size) {
                char c = buffer[i + j];
                printf("%c", (c >= 32 && c <= 126) ? c : '.');
            } else {
                printf(" ");
            }
        }
        printf("\n");
    }
}

static void simple_prompt() {
    printf("> ");
}

static void shell_ls() {
    fat16_dir_entry_reset_i(); // Reset iteration 

    char name[16];
    fat16_get_current_dir_name(name); 
    printf("Current directory: %s\n\n", name);

    while (1) {
        if (fat16_next_dir_entry()) {
            // Reached end
            break;
        }
        
        fat16_get_dir_entry_name(name);
        uint32_t file_size = fat16_get_dir_entry_size(); // in bytes
        if (fat16_get_dir_entry_isdir()) {
            printf("<DIR>             %s\n", name);
        } else {
            printf("%10u bytes  %s\n", file_size, name);
        }
    }
    printf("\n");
}

static void shell_cd(char *dirname) {
    uint8_t ret = fat16_dir_cd(dirname);
    if(ret != FAT16_SUCCESS) {
        printf("cd failed: %u\n", ret);
    }
}

uint8_t read_buf[64];
volatile uint8_t* PROGRAM_MEM = (volatile uint8_t*)0x008000; // 32 KB

static void run_file(char *filename) {
    uint8_t ret = fat16_open_file(filename);
    if(ret != FAT16_SUCCESS) {
        printf("open_file failed: %u\n", ret);
        return;
    }

    uint32_t pos = 0;
    uint32_t file_size = fat16_fsize();

    while(pos < file_size) {
        memset(read_buf, 0, 64);

        ret = fat16_fread(read_buf, 64);
        if(ret != FAT16_SUCCESS) {
            printf("fat16_fread failed: %u\n", ret);
            return;
        } 
        
        for(int i=0;i<64;i++) {
            PROGRAM_MEM[pos+i] = read_buf[i];
        }

        //hex_dump(read_buf, 64);

        pos += 64;
    }

    printf("Calling program at 0x8000\n");

    int ret_val = ((int (*)(void))0x08000)();

    printf("Program returned %i\n", ret_val);
}

static void dump_file(char *filename) {
    uint8_t ret = fat16_open_file(filename);
    if(ret != FAT16_SUCCESS) {
        printf("open_file failed: %u\n", ret);
        return;
    }

    uint32_t pos = 0;
    uint32_t file_size = fat16_fsize();

    while(pos < file_size) {
        memset(read_buf, 0, 64);

        ret = fat16_fread(read_buf, 64);
        if(ret != FAT16_SUCCESS) {
            printf("fat16_fread failed: %u\n", ret);
            return;
        }   

        hex_dump(read_buf, 64);

        pos += 64;
    }
}

static void read_line(char *cmd, int maxLen) {
    int pos = 0;
    while (1) {
        // Wait for input
        while (!uart_available()) { /* busy loop */ }

        char c = uart_getc();
        if (c == '\r' || c == '\n') {
            cmd[pos] = '\0';
            printf("\n");
            break;
        }
        if (c == '\b') {
            if (pos > 0) {
                pos--;
                printf("\b \b");
            }
        } else {
            if (pos < maxLen - 1) {
                cmd[pos++] = c;
                //uart_putc(c);
                printf("%c", c);
            }
        }
    }
}

void vgainit() {
    if(!TVGA_init()) {
        printf("TVGA_init() failed\n");
        return;
    }
    TVGA_set_mode_03h();

    TVGA_tty_init();
}


void main(void) {
    counter_nmi_set(COUNTER_NMI_TICK_100Hz);

    printf_set_output(uart_putc);
    printf("\nHello World! IDE TEST\n");

    char ide_dev_name[48];

    ide_reset();

    if(!ide_get_drive_name(ide_dev_name)) {
        printf("Failed to get device name\n");
        while(1);
    }
    printf("IDE device name: %s\n", ide_dev_name);

    uint8_t ret = fat16_search_and_init();
    if(ret != FAT16_SUCCESS) {
        printf("FAT16 init failed: %u\n", ret);
        while(1);
    }

    // Open root directory
    ret = fat16_open_dir(0);
    if(ret != FAT16_SUCCESS) {
        printf("open_dir(0) failed: %u\n", ret);
        while(1);
    }

    // Simple command loop
    while(1) {
        char cmd[32];
        simple_prompt();
        read_line(cmd, sizeof(cmd));

        if (strncmp(cmd, "ls", 2) == 0) {
            shell_ls();
        } else if (strncmp(cmd, "cd ", 3) == 0) {
            shell_cd(cmd + 3);
        } else if (strncmp(cmd, "exit", 4) == 0) {
            printf("Exiting shell.\n");
            break;
        } else if (strncmp(cmd, "dump ", 5) == 0 ) {
            dump_file(cmd + 5);
        } else if (strncmp(cmd, "run ", 4) == 0) {
            run_file(cmd + 4);
        } else if (strncmp(cmd, "vgainit", 7) == 0) {
            vgainit();
        } else if (strncmp(cmd, "setoutput vga", 13) == 0) {
            printf_set_output(TVGA_tty_putc);
            printf("\nSwitched to VGA\n");
        } else if (strncmp(cmd, "setoutput uart", 14) == 0) {
            printf_set_output(uart_putc);
            printf("\nSwitched to UART\n");
        } else if (strncmp(cmd, "color ", 6) == 0) { 
            TVGA_set_fg_color(cmd[6] - 'A');
            
        } else {
            printf("Unknown command.\n");
        }
    }

    while(1);

}