/*
 * CyanxOS - ISR (Interrupt Service Routine) Handler
 */

#ifndef ISR_H
#define ISR_H

#include <cyanxos.h>

/* ISR handler function type */
typedef void (*isr_handler_t)(cpu_state_t *state);

/* Initialize ISR */
void isr_init(void);

/* Register ISR handler */
void isr_register(u8 num, isr_handler_t handler);

/* Register IRQ handler */
void irq_register(u8 irq, isr_handler_t handler);

/* Handle ISR */
void isr_handler(cpu_state_t *state);

/* Handle IRQ */
void irq_handler(cpu_state_t *state);

/* Exception names */
const char *isr_exception_name(u8 num);

#endif /* ISR_H */