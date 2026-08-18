/*
 * CyanxOS - VGA Text Mode Driver Implementation
 */

#include <vga.h>
#include <arch/x86.h>
#include <string.h>
#include <stdarg.h>

/* VGA state */
static struct {
    int x;
    int y;
    u8 color;
    bool cursor_enabled;
} vga_state = {
    .x = 0,
    .y = 0,
    .color = VGA_MAKE_ATTR(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK),
    .cursor_enabled = true
};

/* VGA I/O ports */
#define VGA_CTRL_REGISTER  0x3D4
#define VGA_DATA_REGISTER  0x3D5
#define VGA_CURSOR_START   0x0A
#define VGA_CURSOR_END     0x0B
#define VGA_CURSOR_HIGH    0x0E
#define VGA_CURSOR_LOW     0x0F

/* Helper: write VGA register */
static void vga_write_reg(u8 reg, u8 data) {
    outb(VGA_CTRL_REGISTER, reg);
    outb(VGA_DATA_REGISTER, data);
}

/* Helper: read VGA register */
static u8 vga_read_reg(u8 reg) {
    outb(VGA_CTRL_REGISTER, reg);
    return inb(VGA_DATA_REGISTER);
}

/* Helper: get video memory pointer */
static u16 *vga_get_buffer(void) {
    return (u16 *)VGA_TEXT_BUFFER;
}

/* Initialize VGA */
void vga_init(void) {
    vga_clear();
    vga_enable_cursor();
    vga_set_cursor(0, 0);
}

/* Clear screen */
void vga_clear(void) {
    u16 *buffer = vga_get_buffer();
    u16 blank = (vga_state.color << 8) | ' ';
    
    for (int i = 0; i < VGA_TOTAL_SIZE; i++) {
        buffer[i] = blank;
    }
    
    vga_state.x = 0;
    vga_state.y = 0;
    vga_update_cursor();
}

/* Set color */
void vga_set_color(vga_color_t fg, vga_color_t bg) {
    vga_state.color = VGA_MAKE_ATTR(fg, bg);
}

/* Get current color */
u8 vga_get_color(void) {
    return vga_state.color;
}

/* Put character at position */
void vga_putc_at(char c, u8 attr, int x, int y) {
    if (x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) {
        return;
    }
    
    u16 *buffer = vga_get_buffer();
    buffer[y * VGA_WIDTH + x] = (attr << 8) | c;
}

/* Put character */
void vga_putc(char c) {
    /* Handle special characters */
    switch (c) {
    case '\n':
        vga_state.x = 0;
        vga_state.y++;
        if (vga_state.y >= VGA_HEIGHT) {
            vga_scroll(1);
            vga_state.y = VGA_HEIGHT - 1;
        }
        vga_update_cursor();
        return;
        
    case '\r':
        vga_state.x = 0;
        vga_update_cursor();
        return;
        
    case '\t':
        vga_state.x = (vga_state.x + 4) & ~3;
        if (vga_state.x >= VGA_WIDTH) {
            vga_state.x = 0;
            vga_state.y++;
            if (vga_state.y >= VGA_HEIGHT) {
                vga_scroll(1);
                vga_state.y = VGA_HEIGHT - 1;
            }
        }
        vga_update_cursor();
        return;
        
    case '\b':
        if (vga_state.x > 0) {
            vga_state.x--;
            vga_putc_at(' ', vga_state.color, vga_state.x, vga_state.y);
        }
        vga_update_cursor();
        return;
    }
    
    /* Put character at current position */
    vga_putc_at(c, vga_state.color, vga_state.x, vga_state.y);
    
    /* Advance position */
    vga_state.x++;
    if (vga_state.x >= VGA_WIDTH) {
        vga_state.x = 0;
        vga_state.y++;
        if (vga_state.y >= VGA_HEIGHT) {
            vga_scroll(1);
            vga_state.y = VGA_HEIGHT - 1;
        }
    }
    
    vga_update_cursor();
}

/* Put string */
void vga_puts(const char *str) {
    while (*str) {
        vga_putc(*str++);
    }
}

/* Update cursor position */
void vga_update_cursor(void) {
    if (!vga_state.cursor_enabled) {
        return;
    }
    
    u16 pos = vga_state.y * VGA_WIDTH + vga_state.x;
    vga_write_reg(VGA_CURSOR_HIGH, (u8)(pos >> 8));
    vga_write_reg(VGA_CURSOR_LOW, (u8)(pos & 0xFF));
}

/* Get cursor position */
void vga_get_cursor(int *x, int *y) {
    *x = vga_state.x;
    *y = vga_state.y;
}

/* Set cursor position */
void vga_set_cursor(int x, int y) {
    if (x < 0) x = 0;
    if (x >= VGA_WIDTH) x = VGA_WIDTH - 1;
    if (y < 0) y = 0;
    if (y >= VGA_HEIGHT) y = VGA_HEIGHT - 1;
    
    vga_state.x = x;
    vga_state.y = y;
    vga_update_cursor();
}

/* Enable cursor */
void vga_enable_cursor(void) {
    vga_state.cursor_enabled = true;
    
    u8 cursor_start = vga_read_reg(VGA_CURSOR_START);
    vga_write_reg(VGA_CURSOR_START, cursor_start & 0xC0);  /* Enable, start at row 0 */
    
    u8 cursor_end = vga_read_reg(VGA_CURSOR_END);
    vga_write_reg(VGA_CURSOR_END, (cursor_end & 0xE0) | 15); /* End at row 15 */
    
    vga_update_cursor();
}

/* Disable cursor */
void vga_disable_cursor(void) {
    vga_state.cursor_enabled = false;
    vga_write_reg(VGA_CURSOR_START, 0x20);  /* Disable cursor */
}

/* Scroll screen */
void vga_scroll(int lines) {
    u16 *buffer = vga_get_buffer();
    
    /* Move lines up */
    for (int y = 0; y < VGA_HEIGHT - lines; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            buffer[y * VGA_WIDTH + x] = buffer[(y + lines) * VGA_WIDTH + x];
        }
    }
    
    /* Clear bottom lines */
    u16 blank = (vga_state.color << 8) | ' ';
    for (int y = VGA_HEIGHT - lines; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            buffer[y * VGA_WIDTH + x] = blank;
        }
    }
}

/* Screen backup */
void vga_backup(u16 *buffer) {
    u16 *vbuf = vga_get_buffer();
    memcpy(buffer, vbuf, VGA_TOTAL_SIZE * sizeof(u16));
}

/* Screen restore */
void vga_restore(const u16 *buffer) {
    u16 *vbuf = vga_get_buffer();
    memcpy(vbuf, buffer, VGA_TOTAL_SIZE * sizeof(u16));
}

/* Printf helper */
static void vga_print_int(int value, int base, bool is_signed) {
    char buffer[32];
    num_to_string(value, buffer, base, is_signed);
    vga_puts(buffer);
}

static void vga_print_ulong(unsigned long value, int base) {
    char buffer[32];
    num_to_string(value, buffer, base, false);
    vga_puts(buffer);
}

/* Printf implementation */
int vga_printf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    int count = 0;
    
    while (*format) {
        if (*format == '%') {
            format++;
            
            /* Handle flags */
            bool pad_zero = false;
            int width = 0;
            
            if (*format == '0') {
                pad_zero = true;
                format++;
            }
            
            (void)pad_zero;  /* Not implemented yet */
            
            /* Handle width */
            while (isdigit(*format)) {
                width = width * 10 + (*format - '0');
                format++;
            }
            
            /* Handle specifier */
            switch (*format) {
            case '%':
                vga_putc('%');
                count++;
                break;
                
            case 'c':
                vga_putc((char)va_arg(args, int));
                count++;
                break;
                
            case 's':
                const char *str = va_arg(args, const char *);
                if (str == NULL) {
                    str = "(null)";
                }
                vga_puts(str);
                count += strlen(str);
                break;
                
            case 'd':
            case 'i':
                vga_print_int(va_arg(args, int), 10, true);
                count++;
                break;
                
            case 'u':
                vga_print_ulong(va_arg(args, unsigned int), 10);
                count++;
                break;
                
            case 'x':
            case 'p':
                vga_print_ulong(va_arg(args, unsigned long), 16);
                count++;
                break;
                
            case 'X':
                vga_puts("0x");
                vga_print_ulong(va_arg(args, unsigned long), 16);
                count += 3;
                break;
                
            case 'o':
                vga_print_ulong(va_arg(args, unsigned int), 8);
                count++;
                break;
                
            case 'l':
                format++;
                if (*format == 'd') {
                    vga_print_int(va_arg(args, long), 10, true);
                    count++;
                } else if (*format == 'u') {
                    vga_print_ulong(va_arg(args, unsigned long), 10);
                    count++;
                } else if (*format == 'x') {
                    vga_print_ulong(va_arg(args, unsigned long), 16);
                    count++;
                }
                break;
                
            default:
                vga_putc('%');
                vga_putc(*format);
                count += 2;
                break;
            }
        } else {
            vga_putc(*format);
            count++;
        }
        
        format++;
    }
    
    va_end(args);
    return count;
}