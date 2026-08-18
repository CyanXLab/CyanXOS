/*
 * CyanxOS - IDT (Interrupt Descriptor Table) Driver
 */

#ifndef IDT_H
#define IDT_H

#include <cyanxos.h>

/* IDT entry types */
#define IDT_TYPE_INTERRUPT      0x0E
#define IDT_TYPE_TRAP           0x0F
#define IDT_TYPE_TASK           0x05

/* IDT flags */
#define IDT_FLAG_PRESENT        0x80
#define IDT_FLAG_RING0          0x00
#define IDT_FLAG_RING1          0x20
#define IDT_FLAG_RING2          0x40
#define IDT_FLAG_RING3          0x60

/* Number of IDT entries */
#define IDT_ENTRIES 256

/* IDT entry structure */
typedef struct {
    u16 offset_low;
    u16 selector;
    u8 reserved;
    u8 type_attr;
    u16 offset_high;
} __attribute__((packed)) idt_entry_t;

/* IDT descriptor */
typedef struct {
    u16 limit;
    u32 base;
} __attribute__((packed)) idt_descriptor_t;

/* Initialize IDT */
void idt_init(void);

/* Set IDT gate */
void idt_set_gate(u8 num, u32 handler, u16 selector, u8 type);

/* Load IDT */
void idt_load(void);

#endif /* IDT_H */