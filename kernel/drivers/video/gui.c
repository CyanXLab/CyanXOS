/*
 * CyanxOS - GUI Implementation
 */

#include <gui.h>
#include <vga.h>
#include <arch/x86.h>

/* GUI state */
static struct {
    bool initialized;
    gui_mode_t mode;
    u32 width;
    u32 height;
    u32 bpp;
} gui_state = {0};

/* GUI initialization - returns 0 on success */
int gui_init(void) {
    /* Initialize in text mode (VGA already initialized) */
    gui_state.initialized = true;
    gui_state.mode = GUI_MODE_TEXT;
    gui_state.width = VGA_WIDTH;
    gui_state.height = VGA_HEIGHT;
    gui_state.bpp = 0;  /* Text mode has no bits-per-pixel */
    
    return 0;  /* Success - text mode GUI is available */
}

/* Get GUI mode */
gui_mode_t gui_get_mode(void) {
    return gui_state.mode;
}

/* Check if GUI is initialized */
bool gui_is_initialized(void) {
    return gui_state.initialized;
}

/* GUI drawing functions - text mode wrappers */
int gui_draw_pixel(u32 x, u32 y, u32 color) {
    if (!gui_state.initialized) return -1;
    if (gui_state.mode == GUI_MODE_TEXT) {
        if (x < VGA_WIDTH && y < VGA_HEIGHT) {
            vga_putc_at(' ', (u8)color, (int)x, (int)y);
            return 0;
        }
    }
    return -1;
}

int gui_draw_rect(u32 x, u32 y, u32 width, u32 height, u32 color) {
    if (!gui_state.initialized) return -1;
    if (gui_state.mode == GUI_MODE_TEXT) {
        for (u32 row = y; row < y + height && row < VGA_HEIGHT; row++) {
            for (u32 col = x; col < x + width && col < VGA_WIDTH; col++) {
                vga_putc_at(' ', (u8)color, (int)col, (int)row);
            }
        }
        return 0;
    }
    return -1;
}

int gui_draw_text(u32 x, u32 y, const char *text, u32 color) {
    if (!gui_state.initialized) return -1;
    if (gui_state.mode == GUI_MODE_TEXT) {
        vga_set_cursor((int)x, (int)y);
        vga_set_color((vga_color_t)((color >> 4) & 0xF), (vga_color_t)(color & 0xF));
        vga_puts(text);
        return 0;
    }
    return -1;
}

/* GUI event handling */
int gui_handle_event(u32 event_type, u32 param1, u32 param2) {
    (void)event_type;
    (void)param1;
    (void)param2;
    return -1;
}
