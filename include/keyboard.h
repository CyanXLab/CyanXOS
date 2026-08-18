/*
 * CyanxOS - Keyboard Driver Header
 */

#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <cyanxos.h>

/* Keyboard ports */
#define KBD_DATA_PORT       0x60
#define KBD_STATUS_PORT     0x64
#define KBD_COMMAND_PORT    0x64

/* Keyboard commands */
#define KBD_CMD_READ        0x20
#define KBD_CMD_WRITE       0x60
#define KBD_CMD_SELF_TEST   0xAA
#define KBD_CMD_INTERFACE   0xAB
#define KBD_CMD_DISABLE     0xAD
#define KBD_CMD_ENABLE      0xAE

/* Keyboard LED commands */
#define KBD_LED_SCROLL      0x01
#define KBD_LED_NUM         0x02
#define KBD_LED_CAPS        0x04

/* Special keys */
#define KEY_NULL            0x00
#define KEY_ESCAPE          0x01
#define KEY_BACKSPACE       0x0E
#define KEY_TAB             0x0F
#define KEY_ENTER           0x1C
#define KEY_LEFT_CTRL       0x1D
#define KEY_LEFT_SHIFT      0x2A
#define KEY_RIGHT_SHIFT     0x36
#define KEY_LEFT_ALT        0x38
#define KEY_CAPS_LOCK       0x3A
#define KEY_F1              0x3B
#define KEY_F2              0x3C
#define KEY_F3              0x3D
#define KEY_F4              0x3E
#define KEY_F5              0x3F
#define KEY_F6              0x40
#define KEY_F7              0x41
#define KEY_F8              0x42
#define KEY_F9              0x43
#define KEY_F10             0x44
#define KEY_F11             0x57
#define KEY_F12             0x58
#define KEY_NUM_LOCK        0x45
#define KEY_SCROLL_LOCK     0x46
#define KEY_HOME            0x47
#define KEY_UP              0x48
#define KEY_PAGE_UP         0x49
#define KEY_LEFT            0x4B
#define KEY_CENTER          0x4C
#define KEY_RIGHT           0x4D
#define KEY_END             0x4F
#define KEY_DOWN            0x50
#define KEY_PAGE_DOWN       0x51
#define KEY_INSERT          0x52
#define KEY_DELETE          0x53

/* Key state */
#define KEY_STATE_RELEASED  0x80

/* Key modifiers */
#define MOD_CTRL            0x01
#define MOD_SHIFT           0x02
#define MOD_ALT             0x04
#define MOD_CAPS            0x08
#define MOD_NUM             0x10

/* Key event */
typedef struct {
    u8 scancode;
    char character;
    u8 modifiers;
    bool pressed;
} key_event_t;

/* Keyboard callback */
typedef void (*keyboard_callback_t)(key_event_t *event);

/* Initialize keyboard */
void keyboard_init(void);

/* Keyboard interrupt handler */
void keyboard_handler(cpu_state_t *state);

/* Register keyboard callback */
int keyboard_register_callback(keyboard_callback_t callback);

/* Get last key event */
key_event_t *keyboard_get_event(void);

/* Get character from keyboard buffer */
char keyboard_getchar(void);

/* Check if key is pressed */
bool keyboard_key_pressed(u8 scancode);

/* Get keyboard state */
u8 keyboard_get_modifiers(void);

/* Set LED state */
void keyboard_set_leds(u8 leds);

/* Keyboard buffer */
#define KBD_BUFFER_SIZE 256

/* Clear keyboard buffer */
void keyboard_clear_buffer(void);

#endif /* KEYBOARD_H */