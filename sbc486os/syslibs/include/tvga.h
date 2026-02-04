/*
    Based off work of marcin-chwedczuk
    https://github.com/marcin-chwedczuk/mega-iso-vga/
*/

#ifndef _TVGA_H
#define _TVGA_H

#include <stdint.h>
#include <stdbool.h>
#include <x86_io.h>

#include "tvga_consts.h"

#define	VGA_AC_INDEX            0x3C0
#define	VGA_AC_WRITE            0x3C0
#define	VGA_AC_READ             0x3C1
#define	VGA_MISC_WRITE          0x3C2
#define VGA_SEQ_INDEX           0x3C4
#define VGA_SEQ_DATA            0x3C5
#define VGA_PEL_MASK            0x3C6
#define	VGA_DAC_READ_INDEX      0x3C7
#define	VGA_DAC_WRITE_INDEX	    0x3C8
#define	VGA_DAC_DATA            0x3C9
#define	VGA_MISC_READ           0x3CC
#define VGA_GC_INDEX            0x3CE
#define VGA_GC_DATA             0x3CF
#define VGA_VIDEO_ENABLE        0x3C3
/*			COLOR emulation		MONO emulation */
#define VGA_CRTC_INDEX          0x3D4		/* 0x3B4 */
#define VGA_CRTC_DATA           0x3D5		/* 0x3B5 */
#define	VGA_INSTAT_READ         0x3DA // Input Status register


#define	VGA_NUM_SEQ_REGS	  5
#define	VGA_NUM_CRTC_REGS	  25
#define	VGA_NUM_GC_REGS		  9
#define	VGA_NUM_AC_REGS		  21
#define	VGA_NUM_REGS		    (1 + VGA_NUM_SEQ_REGS + VGA_NUM_CRTC_REGS + VGA_NUM_GC_REGS + VGA_NUM_AC_REGS)

#define VGA_WIDTH  80
#define VGA_HEIGHT 25

#define VGA_COLOR_BLACK         0x0
#define VGA_COLOR_BLUE          0x1
#define VGA_COLOR_GREEN         0x2
#define VGA_COLOR_CYAN          0x3
#define VGA_COLOR_RED           0x4
#define VGA_COLOR_MAGENTA       0x5
#define VGA_COLOR_BROWN         0x6
#define VGA_COLOR_LIGHT_GRAY    0x7
#define VGA_COLOR_DARK_GRAY     0x8
#define VGA_COLOR_LIGHT_BLUE    0x9
#define VGA_COLOR_LIGHT_GREEN   0xA
#define VGA_COLOR_LIGHT_CYAN    0xB
#define VGA_COLOR_LIGHT_RED     0xC
#define VGA_COLOR_LIGHT_MAGENTA 0xD
#define VGA_COLOR_YELLOW        0xE
#define VGA_COLOR_WHITE         0xF



extern volatile uint8_t* TVGA_graphics_mem;
extern volatile uint16_t* TVGA_text_mem;
extern volatile uint8_t* TVGA_text_mem8;
//volatile uint8_t* TVGA_graphics_mem = (volatile uint8_t*)0x0A0000;
//volatile uint8_t* TVGA_text_mem = (volatile uint8_t*)0x0B8000;

static inline uint16_t make_vga_entry(char c, uint8_t color) { // tty helper
    return (uint16_t)c | ((uint16_t)color << 8);
}
static inline uint8_t make_vga_color(uint8_t fg, uint8_t bg) {
    return (bg << 4) | fg;
}


/// @brief Initialize TVGA graphics card
/// @return True on success, false on fail / no card present
bool TVGA_init();

/// @brief Set TVGA graphics card to mode 03h (80x25 16 color text mode)
void TVGA_set_mode_03h();

/// @brief Set TVGA graphics card to mode 13h (320x200 256 color graphics mode)
void TVGA_set_mode_13h();


// graphics mode helper routines

/// @brief Draw pixel on graphics screen
/// @param x X coordinate
/// @param y Y coordinate
/// @param color Mode 13h color
void TVGA_draw_pixel(int x, int y, uint8_t color);

/// @brief Draw line on graphics screen
/// @param x0 Start X
/// @param y0 Start Y
/// @param x1 End X
/// @param y1 End Y
/// @param color Mode 13h color
void TVGA_draw_line(int x0, int y0, int x1, int y1, uint8_t color);

/// @brief Draw empty rect on graphics screen
/// @param x Start X
/// @param y Start Y
/// @param w Width
/// @param h Height
/// @param color Mode 13h color
void TVGA_draw_rect(int x, int y, int w, int h, uint8_t color);

/// @brief Draw filled rect on graphics screen
/// @param x Start X
/// @param y Start Y
/// @param w Width
/// @param h Height
/// @param color Mode 13h color
void TVGA_fill_rect(int x, int y, int w, int h, uint8_t color);

/// @brief Draw character on screen using 8x16 VGA font
/// @param x X position
/// @param y Y position
/// @param c Character
/// @param color Mode 13h color
/// @param size Size
void TVGA_draw_char(int x, int y, char c, uint8_t color, int size);


/// @brief Draw string on screen using TVGA_draw_char method
/// @param x X position
/// @param y Y position
/// @param str Text string
/// @param color Mode 13h color
/// @param size Size
void TVGA_draw_text(int x, int y, const char* str, uint8_t color, int size);

// text mode helper routines

/// @brief Initialize/reset terminal mode text screen. Make sure to call TVGA_set_mode_03h() before
void TVGA_tty_init();

/// @brief Set printed characters color
/// @param color VGA color
void TVGA_set_fg_color(uint8_t color); 

/// @brief Set printed characters background color
/// @param color VGA color
void TVGA_set_bg_color(uint8_t color);

/// @brief Clear terminal text screen with bg_color and go to cursor pos 0, 0
void TVGA_tty_clear_screen();

/// @brief Print character on screen
/// @param c Character
void TVGA_tty_putc(char c);

/// @brief Print string on screen using TVGA_tty_putc
/// @param str Text string
void TVGA_tty_puts(const char* str);

/// @brief Set current cursor position on screen
/// @param x Cursor X
/// @param y Cursor Y
void TVGA_tty_set_cursor(uint8_t x, uint8_t y);

/// @brief Fetch current cursor position from screen
/// @param x Returned cursor X
/// @param y Returned cursor Y
void TVGA_tty_get_cursor(uint8_t* x, uint8_t* y);

/// @brief Save TTY content and state to memory
void TVGA_tty_save_state();

/// @brief Restore TTY content and state from memory
void TVGA_tty_restore_state();


#endif