/*
 * CyanxOS - GUI Interface Header
 */

#ifndef GUI_H
#define GUI_H

#include <cyanxos.h>

/* GUI modes */
typedef enum {
    GUI_MODE_TEXT = 0,    /* VGA text mode (80x25) */
    GUI_MODE_GRAPHIC = 1  /* VBE graphic mode (future) */
} gui_mode_t;

/* GUI initialization - returns 0 on success */
int gui_init(void);

/* Get current GUI mode */
gui_mode_t gui_get_mode(void);

/* Check if GUI is initialized */
bool gui_is_initialized(void);

/* GUI drawing functions */
int gui_draw_pixel(u32 x, u32 y, u32 color);
int gui_draw_rect(u32 x, u32 y, u32 width, u32 height, u32 color);
int gui_draw_text(u32 x, u32 y, const char *text, u32 color);

/* GUI event handling */
int gui_handle_event(u32 event_type, u32 param1, u32 param2);

#endif /* GUI_H */
