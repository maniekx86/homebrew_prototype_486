#include <stdint.h>
#include <stdbool.h>

#include "../include/tvga.h"

volatile uint8_t* TVGA_graphics_mem = (volatile uint8_t*)0x0A0000;
volatile uint16_t* TVGA_text_mem = (volatile uint16_t*)0x0B8000;
volatile uint8_t* TVGA_text_mem8 = (volatile uint8_t*)0x0B8000;

static void VgaIoWriteIx(uint32_t addr, uint16_t valIx) {
    outb(addr, valIx & 0xFFu);
    __asm__ __volatile__("nop; nop; nop; nop");
    outb(addr + 1, (valIx >> 8) & 0xFFu);
    __asm__ __volatile__("nop; nop; nop; nop");
}
static uint8_t VgaIoReadIx(uint32_t addr, uint8_t ix) {
    uint16_t data = 0;
    outb(addr, ix);
    __asm__ __volatile__("nop; nop; nop; nop");
    return inb(addr + 1);
}

// ---------------------------------------------------------- //
// ----------------- TVGA8900C INIT CODE -------------------- //
// ---------------------------------------------------------- //
/*
    This code was orginally made for TVGA9000I but
    after few small changes it works fine on TVGA8900C

    Big thanks to
    https://github.com/marcin-chwedczuk/mega-iso-vga/
*/



static void sub_2EA() {
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x000B); // Set oldmode
}

static uint8_t sub_292() {
    sub_2EA();                         // Set oldmode
    return (VgaIoReadIx(VGA_SEQ_INDEX, 0x0D)); // Old mode VGA_SEQ_INDEX.0x0D read
}
static uint8_t sub_4D9() {
    uint8_t al;
  
    al = sub_292() & 0x0E;
    if (al != 0x0C) return (1); // return no zero
    al = inb(VGA_MISC_READ) & 0x67;
    if (al != 0x67) return (1); // return no zero
    return (0);
}
static uint8_t sub_26A() {
    VgaIoReadIx(VGA_SEQ_INDEX, 0x0B); // New mode set
    VgaIoWriteIx(VGA_SEQ_INDEX, (((VgaIoReadIx(VGA_SEQ_INDEX, 0x0E) | 0x80) ^ 2) << 8) + 0x0E);
    return (VgaIoReadIx(VGA_SEQ_INDEX, 0x0C));
}

static void sub_179() {
    // SP BP manipulate
    
    // VgaIoWriteIx(VGA_SEQ_INDEX, (((sub_26A() | 0x42) & 0xFE) << 8) + 0x0C);
    //
    // 3C4h index 0Ch (R/W): Power Up Mode Register 1
    // TVGA8900C -> 5  (8900C)  If set enables access to upper 512KB in non-paged modes
    // Must be clear in text and CGA modes!
    VgaIoWriteIx(VGA_SEQ_INDEX, ((((sub_26A() | 0x42) & 0xFE) & 0xDF) << 8) + 0x0C); 
    
  
    VgaIoWriteIx(VGA_SEQ_INDEX, ((VgaIoReadIx(VGA_SEQ_INDEX, 0x0F) | 0x80) << 8) + 0x0F);
    VgaIoWriteIx(VGA_SEQ_INDEX, (((VgaIoReadIx(VGA_SEQ_INDEX, 0x0E) & 0x7F) ^ 2) << 8) + 0x0E);
}

static void sub_51A() {
    uint8_t al, bh;
    bh = (sub_26A() | 0x80) & 0xFE;
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x2407);
    outb(VGA_MISC_WRITE, 0x01);
    
    if (!((al = VgaIoReadIx(VGA_CRTC_INDEX, 0x28)) & 0x0C)) {
        al |= 0x04;
        VgaIoWriteIx(VGA_CRTC_INDEX, (al << 8) + 0x28);
    }

    VgaIoWriteIx(VGA_SEQ_INDEX, ((VgaIoReadIx(VGA_SEQ_INDEX, 0x0F) & 0x7F) << 8) + 0x0F);
    VgaIoWriteIx(VGA_SEQ_INDEX, (bh << 8) + 0x0C);
    VgaIoWriteIx(VGA_SEQ_INDEX, (((VgaIoReadIx(VGA_SEQ_INDEX, 0x0E) & 0x7F) ^ 2) << 8) + 0x0E);
    
    if (VgaIoReadIx(VGA_SEQ_INDEX, 0x0F) & 0x08) sub_179();
    
    sub_2EA(); // Old mode
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x200D);
    VgaIoWriteIx(VGA_SEQ_INDEX, 0xA00E);
    VgaIoReadIx(VGA_SEQ_INDEX, 0x0B); // New mode
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x020E);
    
    if (!((al = VgaIoReadIx(VGA_GC_INDEX, 0x06)) & 0x0C)) VgaIoWriteIx(VGA_GC_INDEX, (((al & 0xF3) | 0x04) << 8) + 0x06);
    
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x000D);
    al = VgaIoReadIx(VGA_CRTC_INDEX, 0x1E);
    VgaIoWriteIx(VGA_CRTC_INDEX, 0x001E);
}

static void TRSubsEnable() {
    outb(VGA_VIDEO_ENABLE, 0x00);

    /* 
    not needed for 8900C
    isa_outb(0x46E8, 0x16);
    isa_outb(0x46E9, 0x00);
    isa_outb(0x102, 0x01);
    isa_outb(0x103, 0x00);
    isa_outb(0x46E8, 0x0E);
    isa_outb(0x46E9, 0x00);
    isa_outb(0x4AE8, 0x00);
    isa_outb(0x4AE9, 0x00);
    */
    outb(0x46E8,0x16);
    outb(0x0102,0x01);
    outb(0x46E8,0x0E);
    outb(0x4aE8,0x00);
}


bool TVGA_init() { // TVGA8900C init
    // basic card detection by checking VGA ROM presence
    volatile uint8_t* VGA_ISA_ROM = (volatile uint8_t*)0x0C0000;
    if(!(VGA_ISA_ROM[0] == 0x55 && VGA_ISA_ROM[1] == 0xAA)) {
        return false;
    }


    TRSubsEnable();
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x000B); //  Force old_mode_registers
    unsigned int chp = inb(VGA_SEQ_DATA); //  Read chip ID and switch to new_mode_registers
    unsigned int old = VgaIoReadIx(VGA_SEQ_INDEX, 0x0E);
    outb(VGA_SEQ_DATA, 0x00);
    unsigned int value = inb(VGA_SEQ_DATA) & 0x0F;
    outb(VGA_SEQ_DATA, old);

    // chp = 4 is 8900C
    /*
    uart_puts("\n\rdetected chip: ");
    char buffer[8];
    itoa(chp, buffer, 16);
    uart_puts(buffer);
    uart_puts("\n\r");
    */

    // For our system limit to 8900C for now 
    // (I don't even have any other Trident VGA ISA cards at this moment)
    if(chp!=0x04) { 
        return false;
    }
  
    outb(VGA_SEQ_DATA, old ^ 2);
  
    uint16_t i = 0;
    outb(VGA_VIDEO_ENABLE, 0x00);

    if (!sub_4D9()) { // fail
        return false;
    }
  
    do {
        outb(VGA_DAC_DATA, 0x00);
        i++;
    } while (i < 768);
  
    outb(VGA_MISC_WRITE, 0x23);
    sub_51A();

    return true;
}

// -----------------------------------------------------/

static void vga_set_mode_registers(const uint8_t* dataptr) {
    outb(VGA_MISC_WRITE, 0x67);  // Before acess registers must be set address sheme
  
    outb(VGA_MISC_WRITE, *dataptr);
    dataptr++;
  
    outb(VGA_INSTAT_READ, *dataptr);
    dataptr++;
  
    for (int i = 0; i < 5; i++) {
        outb(VGA_SEQ_INDEX, i);
        outb(VGA_SEQ_INDEX + 1, *dataptr);
        dataptr++;
    }
  
    VgaIoWriteIx(VGA_CRTC_INDEX, 0x0E11);
    VgaIoReadIx(VGA_CRTC_INDEX, 0x11);
  
    for (int i = 0; i < 25; i++) {
        VgaIoWriteIx(VGA_CRTC_INDEX, ((*dataptr) << 8) + i);
        dataptr++;
    }
  
    for (int i = 0; i < 9; i++) {
        VgaIoWriteIx(VGA_GC_INDEX, ((*dataptr) << 8) + i);
        dataptr++;
    }
  
    inb(VGA_INSTAT_READ);
  
    for (int i = 0; i < 21; i++) {
        inb(VGA_INSTAT_READ);
        outb(VGA_AC_INDEX, i);
        outb(VGA_AC_INDEX, *dataptr);
        dataptr++;
    }
    VgaIoWriteIx(VGA_GC_INDEX, 0x3A0B);
    inb(VGA_INSTAT_READ);
    outb(VGA_AC_INDEX, 0x20);
    outb(VGA_PEL_MASK, 0xFF);
}



static void palette_set_color(uint8_t color, uint8_t r, uint8_t g, uint8_t b) {
    outb(VGA_DAC_WRITE_INDEX, color);

    outb(VGA_DAC_DATA, r);

    outb(VGA_DAC_DATA, g);

    outb(VGA_DAC_DATA, b);
}

static void vga_set_coursor_pos(uint8_t x, uint8_t y) {
    uint16_t pos = 80 * y + x;
  
    // Set the high byte of cursor position
    outb(VGA_CRTC_INDEX, 0x0F);
    outb(VGA_CRTC_DATA, (uint8_t)(pos & 0xFF));
  
    // Set the low byte of cursor position
    outb(VGA_CRTC_INDEX, 0x0E);
    outb(VGA_CRTC_DATA, (uint8_t)((pos >> 8) & 0xFF));
  }
  
static void vga_cursor_visible(bool visible) {
    outb(VGA_CRTC_INDEX, 0x0A);
    uint8_t reg = inb(VGA_CRTC_DATA);
  
    if (visible) {
        // Clear the 5th bit to enable the cursor
        reg &= ~0x20;
    } else {
        // Set the 5th bit to disable the cursor
        reg |= 0x20;
    }
  
    outb(VGA_CRTC_INDEX, 0x0A);
    outb(VGA_CRTC_DATA, reg);
}

static void palette_load_256() {
    uint16_t j = 0;
    uint16_t i;

    __asm__ __volatile__("nop; nop; nop; nop;nop; nop;");
    
    for (i = 0; i < 768; i += 3) {
        palette_set_color(j, tvga_consts_pal256[i], tvga_consts_pal256[i + 1], tvga_consts_pal256[i + 2]);
        j++;
    }
}
static void palette_load_16() { // Probably a bug here, we set 64 instead of 16 colors
    uint16_t j = 0;
    uint16_t i;
    for (i = 0; i < 192; i += 3) {
        palette_set_color(j, tvga_consts_pal16[i], tvga_consts_pal16[i + 1], tvga_consts_pal16[i + 2]);
        j++;
    }
}

static void vga_load_font() {
    VgaIoWriteIx(VGA_GC_INDEX, 0x0005);
    VgaIoWriteIx(VGA_GC_INDEX, 0x0406);
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x0402);
  
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x0604);
  
    uint32_t ptr = 0;
    volatile uint8_t* VGA_MEM = (volatile uint8_t*)0x0A0000;

    for (int i = 0; i < 1024 * 4; i++) {
      if (!(i % 16) && (i > 0)) {
        ptr += 16;
      }
      //isa_write_byte(ptr++, Font8x16[i + 1]);
      VGA_MEM[ptr++] = tvga_consts_font8x16[i + 1];
      
    }
  
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x0302);
  
    VgaIoWriteIx(VGA_SEQ_INDEX, 0x0204);
    VgaIoWriteIx(VGA_GC_INDEX, 0x1005);
    VgaIoWriteIx(VGA_GC_INDEX, 0x0E06);
}

uint8_t tvga_current_mode = 0;

void TVGA_set_mode_03h() {
    if(tvga_current_mode==3) return;

    vga_set_mode_registers(tvga_consts_mode03h);
    palette_load_16();
    vga_load_font();
    vga_cursor_visible(true);
    vga_set_coursor_pos(0,0);

    tvga_current_mode = 3;
}

void TVGA_set_mode_13h() {
    if(tvga_current_mode==13) return;

    vga_set_mode_registers(tvga_consts_mode13h);
    palette_load_256(); 

    tvga_current_mode = 13;
}


// ---------------------------------------------------------- //
// --------------------- HELPER ROUTINES -------------------- //
// ---------------------------------------------------------- //



//           ---------- GRAPHICS HELPERS ----------            ///

void TVGA_draw_pixel(int x, int y, uint8_t color) {
    if (x < 0 || x >= 320 || y < 0 || y >= 200) return;
    TVGA_graphics_mem[y * 320 + x] = color;
}

void TVGA_draw_line(int x0, int y0, int x1, int y1, uint8_t color) {
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy, e2;

    while (1) {
        TVGA_draw_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}


void TVGA_draw_rect(int x, int y, int w, int h, uint8_t color) {
    // faster than using tvga_draw_line
    for(int dx = 0; dx < w; dx++) {
        TVGA_draw_pixel(x+dx, y, color);
        TVGA_draw_pixel(x+dx, y+h, color);
    }
    for(int dy = 0; dy< h; dy++) {
        TVGA_draw_pixel(x, y+dy, color);
        TVGA_draw_pixel(x+w, y+dy, color);
    }
}

void TVGA_fill_rect(int x, int y, int w, int h, uint8_t color) {
    for(int dx = 0; dx < w; dx++) {
        for(int dy = 0; dy< h; dy++) {
            TVGA_draw_pixel(x+dx, y+dy, color);
        }
    }
}

void TVGA_draw_char(int x, int y, char c, uint8_t color, int size) {
    // Each glyph is 8 pixels wide, 16 pixels tall
    // The first byte of tvga_consts_font8x16 is the font size indicator (0x10),
    // so the actual glyph data starts at index 1.
    // Each character is stored in 16 consecutive bytes.
    // For character 'c', the offset is (c * 16) + 1.

    uint16_t glyph_offset = (c * 16) + 1;

    for (int row = 0; row < 16; row++) {
        // One row of glyph data
        uint8_t row_data = tvga_consts_font8x16[glyph_offset + row];

        // For each of the 8 bits in row_data:
        for (int bit = 0; bit < 8; bit++) {
            // If set, draw the pixel(s)
            if (row_data & (1 << (7 - bit))) {
                // Draw 'size' x 'size' block for scaling
                for (int dy = 0; dy < size; dy++) {
                    for (int dx = 0; dx < size; dx++) {
                        TVGA_draw_pixel(
                            x + (bit * size) + dx,
                            y + (row * size) + dy,
                            color
                        );
                    }
                }
            }
        }
    }

}

void TVGA_draw_text(int x, int y, const char* str, uint8_t color, int size) {
    // each char is (8 * size) wide
    int cursor_x = x;
    while (*str) {
        // newline
        if (*str == '\n') {
            y += 16 * size;
            cursor_x = x;
            str++;
            continue;
        }
        TVGA_draw_char(cursor_x, y, *str, color, size);
        // move cursor
        cursor_x += 8 * size;
        str++;
    }
}


//           ---------- TEXT MODE HELPERS ----------           ///

static uint8_t tty_cursor_x = 0;
static uint8_t tty_cursor_y = 0;
static uint8_t tty_color; // bg and fg

// Keep a backup buffer for saving/restoring
static uint16_t tty_saved_buffer[VGA_WIDTH * VGA_HEIGHT]; // 80*25*2 = 4000 bytes of RAM, ouch but helpful
static uint8_t  tty_saved_cursor_x;
static uint8_t  tty_saved_cursor_y;
static uint8_t  tty_saved_color;


void TVGA_tty_clear_screen() {
    uint16_t blank = make_vga_entry(' ', tty_color);
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        TVGA_text_mem[i] = blank;
    }
    tty_cursor_x = 0;
    tty_cursor_y = 0;
    vga_set_coursor_pos(0, 0);
}

static void TVGA_tty_scroll_if_needed() {
    if (tty_cursor_y < VGA_HEIGHT) {
        return; 
    }
    // Move everything up one line
    for (int row = 1; row < VGA_HEIGHT; row++) {
        for (int col = 0; col < VGA_WIDTH; col++) {
            TVGA_text_mem[(row - 1) * VGA_WIDTH + col] = TVGA_text_mem[row * VGA_WIDTH + col];
        }
    }
    // Clear last line
    uint16_t blank = make_vga_entry(' ', tty_color);
    for (int col = 0; col < VGA_WIDTH; col++) {
        TVGA_text_mem[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = blank;
    }
    tty_cursor_y = VGA_HEIGHT - 1;
}

void TVGA_set_fg_color(uint8_t color) {
    tty_color = (tty_color & 0xF0) | (color & 0x0F);
}

void TVGA_set_bg_color(uint8_t color) {
    tty_color = (tty_color & 0x0F) | ((color & 0x0F) << 4);
}

void TVGA_tty_init() {
    tty_color = 0;
    TVGA_set_fg_color(VGA_COLOR_LIGHT_GRAY);
    TVGA_set_bg_color(VGA_COLOR_BLACK);
    TVGA_tty_clear_screen();
}

void TVGA_tty_putc(char c) {
    // Handle backspace
    if (c == '\b') {
        if (tty_cursor_x > 0) {
            tty_cursor_x--;
        } else if (tty_cursor_y > 0) {
            tty_cursor_y--;
            tty_cursor_x = VGA_WIDTH - 1;
        }
        // Overwrite the old character with a space
        TVGA_text_mem[tty_cursor_y * VGA_WIDTH + tty_cursor_x] = make_vga_entry(' ', tty_color);
        vga_set_coursor_pos(tty_cursor_x, tty_cursor_y);
        return;
    }
    // Handle newline
    if (c == '\n') {
        tty_cursor_x = 0;
        tty_cursor_y++;
        TVGA_tty_scroll_if_needed();
        vga_set_coursor_pos(tty_cursor_x, tty_cursor_y);
        return;
    }
    // Other ASCII
    TVGA_text_mem[tty_cursor_y * VGA_WIDTH + tty_cursor_x] = make_vga_entry(c, tty_color);
    tty_cursor_x++;
    // wrap line
    if (tty_cursor_x >= VGA_WIDTH) {
        tty_cursor_x = 0;
        tty_cursor_y++;
    }
    // check scroll
    TVGA_tty_scroll_if_needed();
    vga_set_coursor_pos(tty_cursor_x, tty_cursor_y);
}

void TVGA_tty_puts(const char* str) {
    while(*str) {
        TVGA_tty_putc(*str++);
    }
}

void TVGA_tty_set_cursor(uint8_t x, uint8_t y) {
    if (x < VGA_WIDTH && y < VGA_HEIGHT) {
        tty_cursor_x = x;
        tty_cursor_y = y;
        vga_set_coursor_pos(x, y);
    }
}

void TVGA_tty_get_cursor(uint8_t* x, uint8_t* y) {
    if (x) *x = tty_cursor_x;
    if (y) *y = tty_cursor_y;
}

void TVGA_tty_save_state() {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        tty_saved_buffer[i] = TVGA_text_mem[i];
    }
    tty_saved_cursor_x = tty_cursor_x;
    tty_saved_cursor_y = tty_cursor_y;
    tty_saved_color = tty_color;
}

void TVGA_tty_restore_state() {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        TVGA_text_mem[i] = tty_saved_buffer[i];
    }
    tty_cursor_x = tty_saved_cursor_x;
    tty_cursor_y = tty_saved_cursor_y;
    tty_color = tty_saved_color;
    vga_set_coursor_pos(tty_cursor_x, tty_cursor_y);
}