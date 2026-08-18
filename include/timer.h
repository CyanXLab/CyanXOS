/*
 * CyanxOS - Timer Driver Header
 */

#ifndef TIMER_H
#define TIMER_H

#include <cyanxos.h>

/* Timer frequency */
#define TIMER_DEFAULT_FREQ 1000  /* 1 KHz */

/* Initialize timer */
void timer_init(u32 frequency);

/* Timer handler */
void timer_handler(cpu_state_t *state);

/* Get current ticks */
u32 timer_get_ticks(void);

/* Sleep for milliseconds */
void timer_sleep(u32 ms);

/* Get time since boot in milliseconds */
u32 timer_get_time_ms(void);

/* Get time since boot in seconds */
u32 timer_get_time_sec(void);

/* Timer callback registration */
typedef void (*timer_callback_t)(u32 ticks);

int timer_register_callback(timer_callback_t callback);
void timer_unregister_callback(u32 id);

#endif /* TIMER_H */