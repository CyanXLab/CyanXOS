/*
 * CyanxOS - Timer Implementation
 */

#include <timer.h>
#include <isr.h>
#include <arch/x86.h>
#include <proc.h>
#include <vga.h>

/* PIT ports */
#define PIT_CHANNEL0    0x40
#define PIT_CHANNEL1    0x41
#define PIT_CHANNEL2    0x42
#define PIT_COMMAND     0x43

/* PIT commands */
#define PIT_CMD_BINARY      0x00
#define PIT_CMD_MODE0       0x00  /* Interrupt on terminal count */
#define PIT_CMD_MODE1       0x02  /* Hardware retriggerable one-shot */
#define PIT_CMD_MODE2       0x04  /* Rate generator */
#define PIT_CMD_MODE3       0x06  /* Square wave generator */
#define PIT_CMD_MODE4       0x08  /* Software triggered strobe */
#define PIT_CMD_MODE5       0x0A  /* Hardware triggered strobe */
#define PIT_CMD_LATCH       0x00  /* Latch count value command */
#define PIT_CMD_LOBYTE      0x10  /* Access low byte only */
#define PIT_CMD_HIBYTE      0x20  /* Access high byte only */
#define PIT_CMD_BOTHBYTE    0x30  /* Access both bytes */
#define PIT_CMD_CHANNEL0    0x00
#define PIT_CMD_CHANNEL1    0x40
#define PIT_CMD_CHANNEL2    0x80
#define PIT_CMD_READBACK    0xC0

/* PIT frequency */
#define PIT_BASE_FREQ   1193182  /* Base frequency in Hz */

/* Timer state */
static struct {
    u32 frequency;
    u32 ticks;
    u32 divisor;
    u32 ms_per_tick;
} timer_state = {0, 0, 0, 0};

/* Timer callbacks */
#define MAX_TIMER_CALLBACKS 16
static struct {
    timer_callback_t callback;
    u32 interval;
    u32 next_trigger;
} timer_callbacks[MAX_TIMER_CALLBACKS];
static u32 num_callbacks = 0;

/* Initialize timer */
void timer_init(u32 frequency) {
    /* Store frequency */
    timer_state.frequency = frequency;
    timer_state.divisor = PIT_BASE_FREQ / frequency;
    timer_state.ms_per_tick = 1000 / frequency;
    timer_state.ticks = 0;
    
    /* Calculate divisor */
    if (timer_state.divisor < 1) {
        timer_state.divisor = 1;
    }
    if (timer_state.divisor > 65535) {
        timer_state.divisor = 65535;
    }
    
    /* Send command byte */
    outb(PIT_COMMAND, PIT_CMD_CHANNEL0 | PIT_CMD_BOTHBYTE | PIT_CMD_MODE2 | PIT_CMD_BINARY);
    
    /* Send divisor */
    outb(PIT_CHANNEL0, timer_state.divisor & 0xFF);          /* Low byte */
    outb(PIT_CHANNEL0, (timer_state.divisor >> 8) & 0xFF);   /* High byte */
    
    /* Register IRQ handler */
    irq_register(0, timer_handler);
}

/* Timer interrupt handler */
void timer_handler(cpu_state_t *state) {
    (void)state;  /* Unused parameter */
    
    /* Increment tick count */
    timer_state.ticks++;
    
    /* Process callbacks */
    for (u32 i = 0; i < num_callbacks; i++) {
        if (timer_callbacks[i].next_trigger <= timer_state.ticks) {
            if (timer_callbacks[i].callback != NULL) {
                timer_callbacks[i].callback(timer_state.ticks);
            }
            timer_callbacks[i].next_trigger = timer_state.ticks + timer_callbacks[i].interval;
        }
    }
    
    /* Call scheduler tick */
    scheduler_tick();
}

/* Get current ticks */
u32 timer_get_ticks(void) {
    return timer_state.ticks;
}

/* Sleep for milliseconds */
void timer_sleep(u32 ms) {
    u32 start = timer_state.ticks;
    u32 end = start + (ms / timer_state.ms_per_tick);
    
    /* Busy wait */
    while (timer_state.ticks < end) {
        cpu_halt();
    }
}

/* Get time in milliseconds */
u32 timer_get_time_ms(void) {
    return timer_state.ticks * timer_state.ms_per_tick;
}

/* Get time in seconds */
u32 timer_get_time_sec(void) {
    return timer_state.ticks / timer_state.frequency;
}

/* Register timer callback */
int timer_register_callback(timer_callback_t callback) {
    if (num_callbacks >= MAX_TIMER_CALLBACKS) {
        return -1;
    }
    
    timer_callbacks[num_callbacks].callback = callback;
    timer_callbacks[num_callbacks].interval = 1;  /* Call every tick */
    timer_callbacks[num_callbacks].next_trigger = timer_state.ticks + 1;
    
    return num_callbacks++;
}

/* Unregister timer callback */
void timer_unregister_callback(u32 id) {
    if (id < num_callbacks) {
        timer_callbacks[id].callback = NULL;
    }
}