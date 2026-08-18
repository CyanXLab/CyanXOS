/*
 * CyanxOS - Kernel Entry Point
 * Production-grade Operating System
 */

#include <cyanxos.h>
#include <string.h>
#include <vga.h>
#include <gdt.h>
#include <idt.h>
#include <isr.h>
#include <timer.h>
#include <keyboard.h>
#include <mouse.h>
#include <disk.h>
#include <mm.h>
#include <proc.h>
#include <fs.h>
#include <syscall.h>
#include <gui.h>
#include <shell.h>
#include <arch/x86.h>

/* Multiboot information structure */
typedef struct {
    u32 flags;
    u32 mem_lower;
    u32 mem_upper;
    u32 boot_device;
    u32 cmdline;
    u32 mods_count;
    u32 mods_addr;
    u32 syms[4];
    u32 mmap_length;
    u32 mmap_addr;
    u32 drives_length;
    u32 drives_addr;
    u32 config_table;
    u32 boot_loader_name;
    u32 apm_table;
    u32 vbe_control_info;
    u32 vbe_mode_info;
    u16 vbe_mode;
    u16 vbe_interface_seg;
    u16 vbe_interface_off;
    u16 vbe_interface_len;
} __attribute__((packed)) multiboot_info_t;

/* Memory types */
#define MMAP_TYPE_AVAILABLE     1
#define MMAP_TYPE_RESERVED      2
#define MMAP_TYPE_ACPI_RECLAIM  3
#define MMAP_TYPE_NVS           4
#define MMAP_TYPE_UNUSABLE      5

/* Kernel stack size */
#ifndef KERNEL_STACK_SIZE
#define KERNEL_STACK_SIZE       16384  /* 16KB */
#endif

/* Kernel stack */
static u8 kernel_stack[KERNEL_STACK_SIZE] __attribute__((aligned(16)));

/* System information */
static struct {
    u32 total_memory;
    u32 available_memory;
    char bootloader_name[64];
    cpu_info_t cpu;
} system_info;

/* Forward declarations */
static void parse_multiboot(multiboot_info_t *mbi);
static void print_banner(void);
static void system_info_dump(void);

/* Kernel panic */
void kernel_panic(const char *msg) {
    /* Output to serial port for debugging */
    const char *panic_msg = "\n\n!!! KERNEL PANIC !!!\n";
    for (int i = 0; panic_msg[i]; i++) {
        outb(0x3F8, panic_msg[i]);  /* COM1 */
    }
    /* Also output the panic message to serial */
    for (int i = 0; msg[i]; i++) {
        outb(0x3F8, msg[i]);
    }
    outb(0x3F8, '\n');
    
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    vga_puts("\n\n!!! KERNEL PANIC !!!\n");
    vga_puts(msg);
    vga_puts("\n\nSystem halted.\n");
    
    /* Halt the CPU */
    __asm__ volatile ("cli");
    while (1) {
        __asm__ volatile ("hlt");
    }
}

/* Early serial output initialization */
static void serial_init(void) {
    outb(0x3F8 + 1, 0x00);    /* Disable all interrupts */
    outb(0x3F8 + 3, 0x80);    /* Enable DLAB (set baud rate divisor) */
    outb(0x3F8 + 0, 0x03);    /* Set divisor to 3 (lo byte) 38400 baud */
    outb(0x3F8 + 1, 0x00);    /* (hi byte) */
    outb(0x3F8 + 3, 0x03);    /* 8 bits, no parity */
    outb(0x3F8 + 2, 0xC7);    /* Enable FIFO, clear them, with 14-byte threshold */
    outb(0x3F8 + 4, 0x0B);    /* IRQs enabled, RTS/DSR set */
}

/* Serial output function */
static void serial_putc(char c) {
    while (!(inb(0x3F8 + 5) & 0x20)) {}  /* Wait until transmit buffer is empty */
    outb(0x3F8, c);
}

static void serial_puts(const char *str) {
    while (*str) {
        serial_putc(*str++);
    }
}

/* Kernel assert failed */
void kernel_assert_failed(const char *file, int line, const char *cond) {
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    vga_printf("\nAssertion failed: %s\n", cond);
    vga_printf("File: %s, Line: %d\n", file, line);
    kernel_panic("Assertion failure");
}

/* Main kernel entry point */
void kernel_main(uint32_t magic, uint32_t addr) {
    multiboot_info_t *mbi = (multiboot_info_t *)addr;
    
    /* Initialize serial port FIRST for early debugging output */
    serial_init();
    serial_puts("\n=== CyanxOS Kernel Starting ===\n");
    
    /* Initialize VGA first for output */
    vga_init();
    serial_puts("VGA initialized\n");
    print_banner();
    
    /* Verify multiboot magic */
    if (magic != 0x2BADB002) {
        vga_printf("Warning: Not loaded by multiboot-compliant bootloader (magic=0x%x)\n", magic);
    }
    
    /* Parse multiboot information */
    parse_multiboot(mbi);
    
    /* Initialize CPU and detect features */
    serial_puts("Initializing CPU... ");
    vga_puts("Initializing CPU... ");
    cpu_init();
    cpu_detect_features(&system_info.cpu);
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize GDT */
    serial_puts("Initializing GDT... ");
    vga_puts("Initializing GDT... ");
    gdt_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize IDT */
    serial_puts("Initializing IDT... ");
    vga_puts("Initializing IDT... ");
    idt_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize ISR handlers */
    serial_puts("Initializing ISRs... ");
    vga_puts("Initializing ISRs... ");
    isr_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize memory management */
    serial_puts("Initializing memory management... ");
    vga_puts("Initializing memory management... ");
    mm_init(mbi->mmap_addr, mbi->mmap_length);
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize process management */
    serial_puts("Initializing process management... ");
    vga_puts("Initializing process management... ");
    proc_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize timer (PIT) */
    serial_puts("Initializing timer... ");
    vga_puts("Initializing timer... ");
    timer_init(1000); /* 1000 Hz */
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize keyboard */
    serial_puts("Initializing keyboard... ");
    vga_puts("Initializing keyboard... ");
    keyboard_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize mouse */
    serial_puts("Initializing mouse... ");
    vga_puts("Initializing mouse... ");
    mouse_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize disk subsystem */
    serial_puts("Initializing disk subsystem... ");
    vga_puts("Initializing disk subsystem... ");
    disk_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize file system */
    serial_puts("Initializing file system... ");
    vga_puts("Initializing file system... ");
    fs_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize system calls */
    serial_puts("Initializing system calls... ");
    vga_puts("Initializing system calls... ");
    syscall_init();
    serial_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Initialize GUI */
    serial_puts("Initializing GUI... ");
    vga_puts("Initializing GUI... ");
    if (gui_init() == 0) {
        vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        vga_puts("OK\n");
        vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    } else {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_puts("FAILED (using text mode)\n");
        vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    }
    
    /* Enable interrupts */
    serial_puts("Enabling interrupts... ");
    vga_puts("Enabling interrupts... ");
    cpu_enable_interrupts();
    serial_puts("OK\n\n");
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("OK\n\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    
    /* Dump system information */
    system_info_dump();
    
    vga_puts("\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLUE);
    vga_puts(" CyanxOS v");
    vga_puts(CYANXOS_VERSION_STRING);
    vga_puts(" initialized successfully! ");
    vga_puts("\n");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("\nStarting system services...\n\n");
    
    /* Start shell directly (no init process yet - no context switching) */
    vga_puts("Starting shell...\n\n");
    serial_puts("Starting shell...\n");
    shell_start();
    
    /* Should never reach here */
    kernel_panic("kernel_main returned");
}

/* Parse multiboot information */
static void parse_multiboot(multiboot_info_t *mbi) {
    /* Get memory information */
    if (mbi->flags & (1 << 0)) {
        system_info.total_memory = (mbi->mem_upper + 1024) * 1024;
        vga_printf("Memory: %u MB total, ", system_info.total_memory / (1024 * 1024));
    }
    
    /* Parse memory map for available memory */
    if (mbi->flags & (1 << 6)) {
        struct multiboot_mmap_entry {
            u32 size;
            u64 addr;
            u64 len;
            u32 type;
        } __attribute__((packed)) *entry = (void *)mbi->mmap_addr;
        struct multiboot_mmap_entry *end = (void *)(mbi->mmap_addr + mbi->mmap_length);
        
        system_info.available_memory = 0;
        while (entry < end) {
            if (entry->type == MMAP_TYPE_AVAILABLE) {
                system_info.available_memory += (u32)(entry->len & 0xFFFFFFFF);
            }
            entry = (void *)((u8 *)entry + entry->size + 4);
        }
        vga_printf("%u MB available\n", system_info.available_memory / (1024 * 1024));
    }
    
    /* Get bootloader name */
    if (mbi->flags & (1 << 9)) {
        const char *name = (const char *)mbi->boot_loader_name;
        size_t len = 0;
        while (name[len] && len < 63) {
            system_info.bootloader_name[len] = name[len];
            len++;
        }
        system_info.bootloader_name[len] = '\0';
        vga_printf("Bootloader: %s\n", system_info.bootloader_name);
    }
}

/* Print CyanxOS banner */
static void print_banner(void) {
    vga_clear();
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts(
        "\n"
        "   ██████╗██╗   ██╗██████╗ ███████╗ ██████╗██╗  ██╗██╗   ██╗███████╗\n"
        "  ██╔════╝╚██╗ ██╔╝██╔══██╗██╔════╝██╔════╝██║  ██║██║   ██║██╔════╝\n"
        "  ██║      ╚████╔╝ ██████╔╝█████╗  ██║     ███████║██║   ██║█████╗  \n"
        "  ██║       ╚██╔╝  ██╔══██╗██╔══╝  ██║     ██╔══██║██║   ██║██╔══╝  \n"
        "  ╚██████╗   ██║   ██████╔╝███████╗╚██████╗██║  ██║╚██████╔╝███████╗\n"
        "   ╚═════╝   ╚═╝   ╚═════╝ ╚══════╝ ╚═════╝╚═╝  ╚═╝ ╚═════╝ ╚══════╝\n"
    );
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("\n  Production-Grade Operating System v");
    vga_puts(CYANXOS_VERSION_STRING);
    vga_puts("\n");
    vga_puts("  ==============================================================\n\n");
}

/* Dump system information */
static void system_info_dump(void) {
    vga_puts("System Information:\n");
    vga_puts("  CPU Vendor: ");
    vga_puts(system_info.cpu.vendor);
    vga_puts("\n");
    vga_puts("  CPU Brand: ");
    vga_puts(system_info.cpu.brand);
    vga_puts("\n");
    vga_printf("  CPU Family: %u, Model: %u, Stepping: %u\n",
               system_info.cpu.family,
               system_info.cpu.model,
               system_info.cpu.stepping);
    vga_printf("  TSC Frequency: %u MHz\n", system_info.cpu.tsc_frequency / 1000000);
    vga_printf("  Total Memory: %u MB\n", system_info.total_memory / (1024 * 1024));
    vga_printf("  Available Memory: %u MB\n", system_info.available_memory / (1024 * 1024));
}