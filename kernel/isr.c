/*
 * CyanxOS - ISR Implementation
 */

#include <isr.h>
#include <arch/x86.h>
#include <vga.h>
#include <timer.h>
#include <keyboard.h>

/* Forward declarations */
static void page_fault_handler(cpu_state_t *state);

/* ISR handlers */
static isr_handler_t isr_handlers[32];

/* IRQ handlers */
static isr_handler_t irq_handlers[16];

/* Exception names */
static const char *exception_messages[] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "BOUND Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 FPU Error",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Hypervisor Injection Exception",
    "VMM Communication Exception",
    "Security Exception",
    "Reserved"
};

/* Get exception name */
const char *isr_exception_name(u8 num) {
    if (num < 32) {
        return exception_messages[num];
    }
    return "Unknown";
}

/* Initialize ISR */
void isr_init(void) {
    /* Register default handlers */
    isr_register(14, page_fault_handler);  /* Page fault */
}

/* Register ISR handler */
void isr_register(u8 num, isr_handler_t handler) {
    if (num < 32) {
        isr_handlers[num] = handler;
    }
}

/* Register IRQ handler */
void irq_register(u8 num, isr_handler_t handler) {
    if (num < 16) {
        irq_handlers[num] = handler;
    }
}

/* ISR handler */
void isr_handler(cpu_state_t *state) {
    u8 num = state->int_no;
    
    /* Call registered handler if exists */
    if (num < 32 && isr_handlers[num] != NULL) {
        isr_handlers[num](state);
    } else {
        /* Handle exception */
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
        vga_printf("\n!!! CPU Exception: %s (INT %u) !!!\n",
                   exception_messages[num], num);
        vga_printf("Error code: 0x%x\n", state->err_code);
        vga_printf("EIP: 0x%x, CS: 0x%x\n", state->eip, state->cs);
        vga_printf("EFLAGS: 0x%x\n", state->eflags);
        vga_printf("EAX: 0x%x, EBX: 0x%x, ECX: 0x%x, EDX: 0x%x\n",
                   state->eax, state->ebx, state->ecx, state->edx);
        vga_printf("ESI: 0x%x, EDI: 0x%x, EBP: 0x%x, ESP: 0x%x\n",
                   state->esi, state->edi, state->ebp, state->esp);
        
        /* Die */
        kernel_panic("Unhandled CPU exception");
    }
}

/* IRQ handler */
void irq_handler(cpu_state_t *state) {
    u8 num = state->int_no - 32;  /* IRQ number (0-15) */
    
    /* Call registered handler if exists */
    if (num < 16 && irq_handlers[num] != NULL) {
        irq_handlers[num](state);
    } else {
        /* Default handling */
        switch (num) {
        case 0:   /* Timer */
            timer_handler(state);
            break;
        case 1:   /* Keyboard */
            keyboard_handler(state);
            break;
        default:
            /* Unknown IRQ */
            break;
        }
    }
    
    /* Send EOI */
    if (num >= 8) {
        outb(0xA0, 0x20);  /* EOI to slave PIC */
    }
    outb(0x20, 0x20);      /* EOI to master PIC */
}

/* Page fault handler */
static void page_fault_handler(cpu_state_t *state) {
    u32 fault_addr = read_cr2();
    
    /* Output to serial port for debugging */
    {
        const char *msg = "\n!!! Page Fault !!!\nFault addr: 0x";
        for (int i = 0; msg[i]; i++) outb(0x3F8, msg[i]);
        char hex_buf[9];
        for (int i = 7; i >= 0; i--) {
            int digit = (fault_addr >> (i * 4)) & 0xF;
            hex_buf[7 - i] = digit < 10 ? '0' + digit : 'A' + digit - 10;
        }
        hex_buf[8] = '\0';
        for (int i = 0; hex_buf[i]; i++) outb(0x3F8, hex_buf[i]);
        outb(0x3F8, '\n');
        const char *msg2 = "EIP: 0x";
        for (int i = 0; msg2[i]; i++) outb(0x3F8, msg2[i]);
        for (int i = 7; i >= 0; i--) {
            int digit = (state->eip >> (i * 4)) & 0xF;
            hex_buf[7 - i] = digit < 10 ? '0' + digit : 'A' + digit - 10;
        }
        hex_buf[8] = '\0';
        for (int i = 0; hex_buf[i]; i++) outb(0x3F8, hex_buf[i]);
        outb(0x3F8, '\n');
        const char *msg3 = "Err: 0x";
        for (int i = 0; msg3[i]; i++) outb(0x3F8, msg3[i]);
        for (int i = 3; i >= 0; i--) {
            int digit = (state->err_code >> (i * 4)) & 0xF;
            hex_buf[3 - i] = digit < 10 ? '0' + digit : 'A' + digit - 10;
        }
        hex_buf[4] = '\0';
        for (int i = 0; hex_buf[i]; i++) outb(0x3F8, hex_buf[i]);
        outb(0x3F8, '\n');
    }
    
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    vga_printf("\n!!! Page Fault !!!\n");
    vga_printf("Fault address: 0x%x\n", fault_addr);
    vga_printf("Error code: 0x%x\n", state->err_code);
    
    /* Analyze error code */
    if (state->err_code & 0x01) {
        vga_puts("Protection violation\n");
    } else {
        vga_puts("Page not present\n");
    }
    
    if (state->err_code & 0x02) {
        vga_puts("Write access\n");
    } else {
        vga_puts("Read access\n");
    }
    
    if (state->err_code & 0x04) {
        vga_puts("User mode\n");
    } else {
        vga_puts("Kernel mode\n");
    }
    
    kernel_panic("Page fault");
}