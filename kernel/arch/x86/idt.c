/*
 * CyanxOS - IDT Implementation
 */

#include <idt.h>
#include <gdt.h>
#include <arch/x86.h>
#include <string.h>

/* IDT entries */
static idt_entry_t idt[IDT_ENTRIES];

/* IDT descriptor - must be set at runtime since static init may not work with objcopy */
static volatile idt_descriptor_t idt_descriptor;

/* ISR and IRQ handler declarations (from assembly) */
extern void isr0();
extern void isr1();
extern void isr2();
extern void isr3();
extern void isr4();
extern void isr5();
extern void isr6();
extern void isr7();
extern void isr8();
extern void isr9();
extern void isr10();
extern void isr11();
extern void isr12();
extern void isr13();
extern void isr14();
extern void isr15();
extern void isr16();
extern void isr17();
extern void isr18();
extern void isr19();
extern void isr20();
extern void isr21();
extern void isr22();
extern void isr23();
extern void isr24();
extern void isr25();
extern void isr26();
extern void isr27();
extern void isr28();
extern void isr29();
extern void isr30();
extern void isr31();

extern void irq0();
extern void irq1();
extern void irq2();
extern void irq3();
extern void irq4();
extern void irq5();
extern void irq6();
extern void irq7();
extern void irq8();
extern void irq9();
extern void irq10();
extern void irq11();
extern void irq12();
extern void irq13();
extern void irq14();
extern void irq15();

/* Set IDT gate */
void idt_set_gate(u8 num, u32 handler, u16 selector, u8 type) {
    idt[num].offset_low = handler & 0xFFFF;
    idt[num].offset_high = (handler >> 16) & 0xFFFF;
    idt[num].selector = selector;
    idt[num].reserved = 0;
    idt[num].type_attr = type;
}

/* Initialize IDT */
void idt_init(void) {
    /* Clear IDT */
    memset(&idt, 0, sizeof(idt));
    
    /* Set CPU exception handlers */
    idt_set_gate(0, (u32)isr0, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(1, (u32)isr1, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(2, (u32)isr2, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(3, (u32)isr3, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_TRAP);
    idt_set_gate(4, (u32)isr4, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_TRAP);
    idt_set_gate(5, (u32)isr5, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(6, (u32)isr6, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(7, (u32)isr7, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(8, (u32)isr8, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(9, (u32)isr9, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(10, (u32)isr10, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(11, (u32)isr11, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(12, (u32)isr12, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(13, (u32)isr13, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(14, (u32)isr14, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(15, (u32)isr15, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(16, (u32)isr16, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(17, (u32)isr17, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(18, (u32)isr18, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(19, (u32)isr19, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(20, (u32)isr20, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(21, (u32)isr21, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(22, (u32)isr22, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(23, (u32)isr23, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(24, (u32)isr24, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(25, (u32)isr25, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(26, (u32)isr26, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(27, (u32)isr27, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(28, (u32)isr28, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(29, (u32)isr29, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(30, (u32)isr30, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(31, (u32)isr31, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    
    /* Set IRQ handlers (remapped to 32-47) */
    idt_set_gate(32, (u32)irq0, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(33, (u32)irq1, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(34, (u32)irq2, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(35, (u32)irq3, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(36, (u32)irq4, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(37, (u32)irq5, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(38, (u32)irq6, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(39, (u32)irq7, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(40, (u32)irq8, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(41, (u32)irq9, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(42, (u32)irq10, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(43, (u32)irq11, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(44, (u32)irq12, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(45, (u32)irq13, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(46, (u32)irq14, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    idt_set_gate(47, (u32)irq15, GDT_KERNEL_CODE, IDT_FLAG_PRESENT | IDT_TYPE_INTERRUPT);
    
    /* Remap PIC */
    outb(0x20, 0x11);  /* Initialize master PIC */
    outb(0xA0, 0x11);  /* Initialize slave PIC */
    outb(0x21, 0x20);  /* Master PIC vector offset (IRQ 0-7 -> INT 32-39) */
    outb(0xA1, 0x28);  /* Slave PIC vector offset (IRQ 8-15 -> INT 40-47) */
    outb(0x21, 0x04);  /* Tell master PIC there's a slave PIC at IRQ2 */
    outb(0xA1, 0x02);  /* Tell slave PIC its cascade identity */
    outb(0x21, 0x01);  /* 8086 mode */
    outb(0xA1, 0x01);  /* 8086 mode */
    outb(0x21, 0x0);   /* Enable all IRQs on master */
    outb(0xA1, 0x0);   /* Enable all IRQs on slave */
    
    /* Set up IDT descriptor at runtime (static init may not work with objcopy) */
    idt_descriptor.limit = sizeof(idt) - 1;
    idt_descriptor.base = (u32)&idt;
    
    /* Load IDT */
    idt_load();
    
    /* Debug: verify IDT was loaded */
    outb(0x3F8, 'I'); outb(0x3F8, 'D'); outb(0x3F8, 'T'); outb(0x3F8, ' ');
    outb(0x3F8, 'l'); outb(0x3F8, 'o'); outb(0x3F8, 'a'); outb(0x3F8, 'd');
    outb(0x3F8, 'e'); outb(0x3F8, 'd'); outb(0x3F8, ':'); outb(0x3F8, ' ');
    outb(0x3F8, 'l'); outb(0x3F8, 'i'); outb(0x3F8, 'm'); outb(0x3F8, 'i');
    outb(0x3F8, 't'); outb(0x3F8, '=');
    outb(0x3F8, '0' + (idt_descriptor.limit >> 12) % 16);
    outb(0x3F8, '0' + (idt_descriptor.limit >> 8) % 16);
    outb(0x3F8, '0' + (idt_descriptor.limit >> 4) % 16);
    outb(0x3F8, '0' + idt_descriptor.limit % 16);
    outb(0x3F8, ','); outb(0x3F8, ' ');
    outb(0x3F8, 'b'); outb(0x3F8, 'a'); outb(0x3F8, 's'); outb(0x3F8, 'e');
    outb(0x3F8, '=');
    outb(0x3F8, '0' + (idt_descriptor.base >> 28) % 16);
    outb(0x3F8, '0' + (idt_descriptor.base >> 24) % 16);
    outb(0x3F8, '0' + (idt_descriptor.base >> 20) % 16);
    outb(0x3F8, '0' + (idt_descriptor.base >> 16) % 16);
    outb(0x3F8, '0' + (idt_descriptor.base >> 12) % 16);
    outb(0x3F8, '0' + (idt_descriptor.base >> 8) % 16);
    outb(0x3F8, '0' + (idt_descriptor.base >> 4) % 16);
    outb(0x3F8, '0' + idt_descriptor.base % 16);
    outb(0x3F8, '\n');
}

/* Load IDT */
void idt_load(void) {
    __asm__ volatile("lidt %0" : : "m"(idt_descriptor));
}