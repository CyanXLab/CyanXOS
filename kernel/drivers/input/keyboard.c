/*
 * CyanxOS - Keyboard Driver Implementation
 */

#include <keyboard.h>
#include <isr.h>
#include <arch/x86.h>
#include <vga.h>
#include <string.h>

/* US keyboard layout */
static const char kbd_us_normal[128] = {
    0,    27,  '1',  '2',  '3',  '4',  '5',  '6',  '7',  '8',  '9',  '0',  '-',  '=',  '\b', '\t',
    'q',  'w',  'e',  'r',  't',  'y',  'u',  'i',  'o',  'p',  '[',  ']',  '\n', 0,    'a',  's',
    'd',  'f',  'g',  'h',  'j',  'k',  'l',  ';',  '\'', '`',  0,    '\\', 'z',  'x',  'c',  'v',
    'b',  'n',  'm',  ',',  '.',  '/',  0,    '*',  0,    ' ',  0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    '7',  '8',  '9',  '-',  '4',  '5',  '6',  '+',  '1',
    '2',  '3',  '0',  '.',  0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0
};

static const char kbd_us_shift[128] = {
    0,    27,  '!',  '@',  '#',  '$',  '%',  '^',  '&',  '*',  '(',  ')',  '_',  '+',  '\b', '\t',
    'Q',  'W',  'E',  'R',  'T',  'Y',  'U',  'I',  'O',  'P',  '{',  '}',  '\n', 0,    'A',  'S',
    'D',  'F',  'G',  'H',  'J',  'K',  'L',  ':',  '"',  '~',  0,    '|',  'Z',  'X',  'C',  'V',
    'B',  'N',  'M',  '<',  '>',  '?',  0,    '*',  0,    ' ',  0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    '7',  '8',  '9',  '-',  '4',  '5',  '6',  '+',  '1',
    '2',  '3',  '0',  '.',  0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0
};

/* Keyboard state */
static struct {
    u8 modifiers;
    bool leds_changed;
    u8 leds;
    key_event_t last_event;
    char buffer[KBD_BUFFER_SIZE];
    u32 buffer_head;
    u32 buffer_tail;
} kbd_state = {0};

/* Keyboard callbacks */
#define MAX_KBD_CALLBACKS 8
static keyboard_callback_t kbd_callbacks[MAX_KBD_CALLBACKS];
static u32 num_kbd_callbacks = 0;

/* Initialize keyboard */
void keyboard_init(void) {
    /* Clear state */
    kbd_state.modifiers = 0;
    kbd_state.leds = 0;
    kbd_state.buffer_head = 0;
    kbd_state.buffer_tail = 0;
    
    /* Register IRQ handler */
    irq_register(1, keyboard_handler);
    
    /* Enable keyboard */
    outb(KBD_COMMAND_PORT, KBD_CMD_ENABLE);
    
    /* Set initial LED state */
    keyboard_set_leds(0);
}

/* Keyboard interrupt handler */
void keyboard_handler(cpu_state_t *state) {
    (void)state;  /* Unused parameter */
    
    /* Read scancode */
    u8 scancode = inb(KBD_DATA_PORT);
    
    /* Check if key is released */
    bool released = (scancode & KEY_STATE_RELEASED) != 0;
    scancode &= ~KEY_STATE_RELEASED;
    
    /* Handle special keys */
    switch (scancode) {
    case KEY_LEFT_CTRL:
        if (released) {
            kbd_state.modifiers &= ~MOD_CTRL;
        } else {
            kbd_state.modifiers |= MOD_CTRL;
        }
        break;
        
    case KEY_LEFT_SHIFT:
    case KEY_RIGHT_SHIFT:
        if (released) {
            kbd_state.modifiers &= ~MOD_SHIFT;
        } else {
            kbd_state.modifiers |= MOD_SHIFT;
        }
        break;
        
    case KEY_LEFT_ALT:
        if (released) {
            kbd_state.modifiers &= ~MOD_ALT;
        } else {
            kbd_state.modifiers |= MOD_ALT;
        }
        break;
        
    case KEY_CAPS_LOCK:
        if (!released) {
            kbd_state.modifiers ^= MOD_CAPS;
            kbd_state.leds_changed = true;
        }
        break;
        
    case KEY_NUM_LOCK:
        if (!released) {
            kbd_state.modifiers ^= MOD_NUM;
            kbd_state.leds_changed = true;
        }
        break;
        
    case KEY_SCROLL_LOCK:
        if (!released) {
            kbd_state.leds ^= KBD_LED_SCROLL;
            kbd_state.leds_changed = true;
        }
        break;
    }
    
    /* Update LEDs */
    if (kbd_state.leds_changed) {
        kbd_state.leds = 0;
        if (kbd_state.modifiers & MOD_CAPS) {
            kbd_state.leds |= KBD_LED_CAPS;
        }
        if (kbd_state.modifiers & MOD_NUM) {
            kbd_state.leds |= KBD_LED_NUM;
        }
        keyboard_set_leds(kbd_state.leds);
        kbd_state.leds_changed = false;
    }
    
    /* Create key event */
    key_event_t event;
    event.scancode = scancode;
    event.pressed = !released;
    event.modifiers = kbd_state.modifiers;
    
    /* Get character */
    if (scancode < 128) {
        const char *layout = (kbd_state.modifiers & MOD_SHIFT) ? kbd_us_shift : kbd_us_normal;
        
        char c = layout[scancode];
        
        /* Handle caps lock */
        if ((kbd_state.modifiers & MOD_CAPS) && isalpha(c)) {
            if (kbd_state.modifiers & MOD_SHIFT) {
                c = tolower(c);
            } else {
                c = toupper(c);
            }
        }
        
        event.character = c;
        
        /* Add to buffer if printable character */
        if (!released && c != 0) {
            kbd_state.buffer[kbd_state.buffer_head] = c;
            kbd_state.buffer_head = (kbd_state.buffer_head + 1) % KBD_BUFFER_SIZE;
        }
    } else {
        event.character = 0;
    }
    
    /* Store last event */
    kbd_state.last_event = event;
    
    /* Call registered callbacks */
    for (u32 i = 0; i < num_kbd_callbacks; i++) {
        if (kbd_callbacks[i] != NULL) {
            kbd_callbacks[i](&event);
        }
    }
}

/* Set keyboard LEDs */
void keyboard_set_leds(u8 leds) {
    outb(KBD_DATA_PORT, 0xED);     /* Set LEDs command */
    io_wait();
    outb(KBD_DATA_PORT, leds);
    io_wait();
}

/* Register keyboard callback */
int keyboard_register_callback(keyboard_callback_t callback) {
    if (num_kbd_callbacks >= MAX_KBD_CALLBACKS) {
        return -1;
    }
    
    kbd_callbacks[num_kbd_callbacks] = callback;
    return num_kbd_callbacks++;
}

/* Get last key event */
key_event_t *keyboard_get_event(void) {
    return &kbd_state.last_event;
}

/* Get character from buffer - blocks until a key is available */
char keyboard_getchar(void) {
    /* Wait until a key is available in the buffer */
    while (kbd_state.buffer_head == kbd_state.buffer_tail) {
        /* Halt CPU until next interrupt (keyboard IRQ will wake us up) */
        __asm__ volatile ("hlt");
    }
    
    char c = kbd_state.buffer[kbd_state.buffer_tail];
    kbd_state.buffer_tail = (kbd_state.buffer_tail + 1) % KBD_BUFFER_SIZE;
    
    return c;
}

/* Check if key is pressed */
bool keyboard_key_pressed(u8 scancode) {
    (void)scancode;  /* Unused parameter */
    
    /* This would require tracking pressed keys state */
    return false;  /* Placeholder */
}

/* Get keyboard modifiers */
u8 keyboard_get_modifiers(void) {
    return kbd_state.modifiers;
}

/* Clear keyboard buffer */
void keyboard_clear_buffer(void) {
    kbd_state.buffer_head = 0;
    kbd_state.buffer_tail = 0;
}