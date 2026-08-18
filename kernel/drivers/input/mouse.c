/*
 * CyanxOS - Mouse Driver Implementation
 * PS/2 mouse driver with scroll wheel support
 */

#include <mouse.h>
#include <isr.h>
#include <arch/x86.h>
#include <vga.h>
#include <string.h>
#include <keyboard.h>

/* Mouse state */
static struct {
    u8 cycle;           /* Current packet cycle (0-3) */
    u8 bytes[4];        /* Raw packet bytes */
    i32 x;              /* Current X position */
    i32 y;              /* Current Y position */
    i32 scroll;         /* Scroll accumulator */
    u8 buttons;         /* Button state */
    u8 flags;           /* Mouse flags */
    bool scroll_mode;   /* Whether mouse has scroll wheel */
    
    /* Movement limits */
    i32 x_min;
    i32 x_max;
    i32 y_min;
    i32 y_max;
    
    /* Callbacks */
    mouse_callback_t callback;
} mouse_state = {0};

/* Mouse command wait */
static void mouse_wait(u8 type) {
    u32 timeout = 100000;
    if (type == 0) {
        /* Wait for controller to be ready to send */
        while (timeout--) {
            if ((inb(KBD_STATUS_PORT) & 0x02) == 0) {
                return;
            }
        }
    } else {
        /* Wait for controller to be ready to receive */
        while (timeout--) {
            if ((inb(KBD_STATUS_PORT) & 0x01) != 0) {
                return;
            }
        }
    }
}

/* Write to mouse */
static void mouse_write(u8 data) {
    mouse_wait(0);
    outb(KBD_COMMAND_PORT, 0xD4);  /* Tell controller to address mouse */
    mouse_wait(0);
    outb(KBD_DATA_PORT, data);
}

/* Read from mouse */
static u8 mouse_read(void) {
    mouse_wait(1);
    return inb(KBD_DATA_PORT);
}

/* Mouse interrupt handler */
void mouse_handler(cpu_state_t *state) {
    (void)state;
    
    u8 byte = inb(KBD_DATA_PORT);
    
    /* Store byte in packet */
    mouse_state.bytes[mouse_state.cycle] = byte;
    mouse_state.cycle++;
    
    /* Check if we have a complete packet */
    u8 packet_size = mouse_state.scroll_mode ? 4 : 3;
    
    if (mouse_state.cycle >= packet_size) {
        mouse_state.cycle = 0;
        
        /* Parse packet */
        u8 flags = mouse_state.bytes[0];
        i32 dx = mouse_state.bytes[1];
        i32 dy = mouse_state.bytes[2];
        
        /* Handle sign extension for movement */
        if (flags & MOUSE_FLAG_X_SIGN) {
            dx |= 0xFFFFFF00;  /* Negative movement */
        }
        if (flags & MOUSE_FLAG_Y_SIGN) {
            dy |= 0xFFFFFF00;  /* Negative movement */
        }
        
        /* Y axis is inverted (up is negative in PS/2 protocol) */
        dy = -dy;
        
        /* Handle overflow */
        if (flags & MOUSE_FLAG_X_OVERFLOW) {
            dx = 0;
        }
        if (flags & MOUSE_FLAG_Y_OVERFLOW) {
            dy = 0;
        }
        
        /* Update position */
        mouse_state.x += dx;
        mouse_state.y += dy;
        
        /* Clamp position */
        if (mouse_state.x < mouse_state.x_min) mouse_state.x = mouse_state.x_min;
        if (mouse_state.x > mouse_state.x_max) mouse_state.x = mouse_state.x_max;
        if (mouse_state.y < mouse_state.y_min) mouse_state.y = mouse_state.y_min;
        if (mouse_state.y > mouse_state.y_max) mouse_state.y = mouse_state.y_max;
        
        /* Update buttons */
        mouse_state.buttons = flags & 0x07;
        
        /* Handle scroll wheel (4th byte) */
        if (mouse_state.scroll_mode && packet_size == 4) {
            i32 scroll_delta = (i8)mouse_state.bytes[3];  /* Sign-extended */
            mouse_state.scroll += scroll_delta;
        }
        
        /* Create event */
        mouse_event_t event;
        event.x = mouse_state.x;
        event.y = mouse_state.y;
        event.dx = dx;
        event.dy = dy;
        event.scroll = mouse_state.scroll_mode ? (i8)mouse_state.bytes[3] : 0;
        event.buttons = mouse_state.buttons;
        event.flags = flags;
        
        /* Call callback */
        if (mouse_state.callback != NULL) {
            mouse_state.callback(&event);
        }
    }
}

/* Initialize mouse */
void mouse_init(void) {
    /* Set default bounds */
    mouse_state.x_min = 0;
    mouse_state.x_max = VGA_WIDTH * 8 - 1;  /* Character width ~8 pixels */
    mouse_state.y_min = 0;
    mouse_state.y_max = VGA_HEIGHT * 16 - 1; /* Character height ~16 pixels */
    mouse_state.x = mouse_state.x_max / 2;
    mouse_state.y = mouse_state.y_max / 2;
    mouse_state.scroll = 0;
    mouse_state.buttons = 0;
    mouse_state.callback = NULL;
    mouse_state.cycle = 0;
    
    /* Enable auxiliary device (mouse) on PS/2 controller */
    mouse_wait(0);
    outb(KBD_COMMAND_PORT, 0xA8);  /* Enable aux device */
    
    /* Tell controller to send commands to mouse */
    mouse_wait(0);
    outb(KBD_COMMAND_PORT, 0xD4);
    mouse_wait(0);
    outb(KBD_DATA_PORT, 0xF6);  /* Set defaults */
    mouse_read();  /* ACK */
    
    /* Enable mouse data reporting */
    mouse_write(0xF4);
    mouse_read();  /* ACK */
    
    /* Try to enable scroll wheel (Intellimouse mode) */
    /* First, set sample rate to 200 */
    mouse_write(0xF3);
    mouse_read();  /* ACK */
    mouse_write(200);
    mouse_read();  /* ACK */
    
    /* Then set sample rate to 100 */
    mouse_write(0xF3);
    mouse_read();  /* ACK */
    mouse_write(100);
    mouse_read();  /* ACK */
    
    /* Then set sample rate to 80 */
    mouse_write(0xF3);
    mouse_read();  /* ACK */
    mouse_write(80);
    mouse_read();  /* ACK */
    
    /* Read device ID to check if scroll wheel is supported */
    mouse_write(0xF2);
    mouse_read();  /* ACK */
    u8 id = mouse_read();
    
    if (id == 3) {
        /* Intellimouse with scroll wheel detected */
        mouse_state.scroll_mode = true;
    } else {
        /* Standard mouse without scroll wheel */
        mouse_state.scroll_mode = false;
    }
    
    /* Setup IRQ12 handler */
    irq_register(12, mouse_handler);
    
    /* Enable mouse IRQ through PIC */
    /* IRQ12 is on slave PIC, need to unmask it */
    u8 slave_mask = inb(0xA1);
    outb(0xA1, slave_mask & ~0x10);  /* Unmask IRQ12 */
}

/* Register mouse callback */
int mouse_register_callback(mouse_callback_t callback) {
    if (mouse_state.callback != NULL) {
        return -1;  /* Already registered */
    }
    mouse_state.callback = callback;
    return 0;
}

/* Unregister mouse callback */
void mouse_unregister_callback(void) {
    mouse_state.callback = NULL;
}

/* Get mouse position */
void mouse_get_position(i32 *x, i32 *y) {
    if (x) *x = mouse_state.x;
    if (y) *y = mouse_state.y;
}

/* Set mouse position */
void mouse_set_position(i32 x, i32 y) {
    mouse_state.x = x;
    mouse_state.y = y;
}

/* Get mouse buttons */
u8 mouse_get_buttons(void) {
    return mouse_state.buttons;
}

/* Get scroll accumulator */
i32 mouse_get_scroll(void) {
    return mouse_state.scroll;
}

/* Reset scroll accumulator */
void mouse_reset_scroll(void) {
    mouse_state.scroll = 0;
}

/* Set mouse bounds */
void mouse_set_bounds(i32 x_min, i32 x_max, i32 y_min, i32 y_max) {
    mouse_state.x_min = x_min;
    mouse_state.x_max = x_max;
    mouse_state.y_min = y_min;
    mouse_state.y_max = y_max;
}

/* Check if scroll wheel is available */
bool mouse_has_scroll(void) {
    return mouse_state.scroll_mode;
}