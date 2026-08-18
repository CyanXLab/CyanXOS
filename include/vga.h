/*
 * CyanxOS - VGA Text Mode Driver
 * Production-grade text console driver
 */

#ifndef VGA_H
#define VGA_H

#include <cyanxos.h>

/* VGA colors */
typedef enum {
    VGA_COLOR_BLACK         = 0,
    VGA_COLOR_BLUE          = 1,
    VGA_COLOR_GREEN         = 2,
    VGA_COLOR_CYAN          = 3,
    VGA_COLOR_RED           = 4,
    VGA_COLOR_MAGENTA       = 5,
    VGA_COLOR_BROWN         = 6,
    VGA_COLOR_LIGHT_GREY    = 7,
    VGA_COLOR_DARK_GREY     = 8,
    VGA_COLOR_LIGHT_BLUE    = 9,
    VGA_COLOR_LIGHT_GREEN   = 10,
    VGA_COLOR_LIGHT_CYAN    = 11,
    VGA_COLOR_LIGHT_RED     = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_LIGHT_BROWN   = 14,
    VGA_COLOR_WHITE         = 15
} vga_color_t;

/* VGA text buffer */
#define VGA_TEXT_BUFFER  0xB8000
#define VGA_WIDTH        80
#define VGA_HEIGHT       25
#define VGA_TOTAL_SIZE   (VGA_WIDTH * VGA_HEIGHT)

/* VGA attributes */
#define VGA_MAKE_ATTR(fg, bg) (((bg) << 4) | (fg))
#define VGA_ATTR_COLOR(attr)  ((attr) & 0x0F)
#define VGA_ATTR_BG(attr)     (((attr) >> 4) & 0x0F)

/* Initialize VGA */
void vga_init(void);

/* Clear screen */
void vga_clear(void);

/* Set color */
void vga_set_color(vga_color_t fg, vga_color_t bg);

/* Get current color */
u8 vga_get_color(void);

/* Put character at position */
void vga_putc_at(char c, u8 attr, int x, int y);

/* Put character */
void vga_putc(char c);

/* Put string */
void vga_puts(const char *str);

/* Print formatted */
int vga_printf(const char *format, ...);

/* Get cursor position */
void vga_get_cursor(int *x, int *y);

/* Set cursor position */
void vga_set_cursor(int x, int y);

/* Enable/disable cursor */
void vga_enable_cursor(void);
void vga_disable_cursor(void);
void vga_update_cursor(void);

/* Scroll screen */
void vga_scroll(int lines);

/* Screen backup/restore */
void vga_backup(u16 *buffer);
void vga_restore(const u16 *buffer);

#endif /* VGA_H */