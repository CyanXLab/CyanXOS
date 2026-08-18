/*
 * CyanxOS - Mouse Driver Header
 * PS/2 mouse driver with scroll wheel support
 */

#ifndef MOUSE_H
#define MOUSE_H

#include <cyanxos.h>

/* Mouse ports (shared with keyboard controller) */
#define MOUSE_DATA_PORT     0x60
#define MOUSE_STATUS_PORT   0x64
#define MOUSE_COMMAND_PORT  0x64

/* Mouse packet flags */
#define MOUSE_FLAG_LEFT_BTN    0x01
#define MOUSE_FLAG_RIGHT_BTN   0x02
#define MOUSE_FLAG_MIDDLE_BTN  0x04
#define MOUSE_FLAG_X_SIGN      0x10
#define MOUSE_FLAG_Y_SIGN      0x20
#define MOUSE_FLAG_X_OVERFLOW  0x40
#define MOUSE_FLAG_Y_OVERFLOW  0x80

/* Mouse event */
typedef struct {
    i32 x;          /* Absolute X position */
    i32 y;          /* Absolute Y position */
    i32 dx;         /* Relative X movement */
    i32 dy;         /* Relative Y movement */
    i32 scroll;     /* Scroll wheel delta (+1 up, -1 down) */
    u8 buttons;     /* Button state (bit 0=left, 1=right, 2=middle) */
    u8 flags;       /* Raw packet flags */
} mouse_event_t;

/* Mouse callback */
typedef void (*mouse_callback_t)(mouse_event_t *event);

/* Initialize mouse */
void mouse_init(void);

/* Mouse interrupt handler */
void mouse_handler(cpu_state_t *state);

/* Register/unregister callback */
int mouse_register_callback(mouse_callback_t callback);
void mouse_unregister_callback(void);

/* Get/set position */
void mouse_get_position(i32 *x, i32 *y);
void mouse_set_position(i32 x, i32 y);

/* Get buttons */
u8 mouse_get_buttons(void);

/* Get/reset scroll */
i32 mouse_get_scroll(void);
void mouse_reset_scroll(void);

/* Set bounds */
void mouse_set_bounds(i32 x_min, i32 x_max, i32 y_min, i32 y_max);

/* Check scroll wheel */
bool mouse_has_scroll(void);

#endif /* MOUSE_H */