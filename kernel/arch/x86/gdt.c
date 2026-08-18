/*
 * CyanxOS - GDT Implementation
 */

#include <gdt.h>
#include <string.h>
#include <arch/x86.h>

/* GDT entry structure */
typedef struct {
    u16 limit_low;
    u16 base_low;
    u8 base_middle;
    u8 access;
    u8 granularity;
    u8 base_high;
} __attribute__((packed)) gdt_entry_t;

/* GDT descriptor */
typedef struct {
    u16 size;
    u32 address;
} __attribute__((packed)) gdt_descriptor_t;

/* Number of GDT entries */
#define GDT_ENTRIES 6

/* GDT entries */
static gdt_entry_t gdt[GDT_ENTRIES];

/* GDT descriptor */
static volatile gdt_descriptor_t gdt_descriptor = {
    .size = sizeof(gdt) - 1,
    .address = (u32)&gdt
};

/* Task State Segment */
static tss_t tss;

/* Set GDT entry */
static void gdt_set_entry(int num, u32 base, u32 limit, u8 access, u8 flags) {
    gdt[num].base_low = (base & 0xFFFF);
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high = (base >> 24) & 0xFF;
    
    gdt[num].limit_low = (limit & 0xFFFF);
    gdt[num].granularity = ((limit >> 16) & 0x0F) | flags;
    
    gdt[num].access = access;
}

/* Initialize GDT */
void gdt_init(void) {
    /* Debug: send marker to serial port */
    outb(0x3F8, 'G');
    
    /* Clear GDT */
    memset(&gdt, 0, sizeof(gdt));
    outb(0x3F8, '1');
    
    /* Null descriptor */
    gdt_set_entry(0, 0, 0, 0, 0);
    outb(0x3F8, '2');
    
    /* Kernel code segment - Non-conforming, Readable */
    gdt_set_entry(1, 0, 0xFFFFFFFF,
                  GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | GDT_ACCESS_SYSTEM |
                  GDT_ACCESS_CODE | GDT_ACCESS_READ,
                  GDT_FLAG_GRANULARITY_4K | GDT_FLAG_SIZE_32BIT);
    outb(0x3F8, '3');
    
    /* Kernel data segment */
    gdt_set_entry(2, 0, 0xFFFFFFFF,
                  GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | GDT_ACCESS_SYSTEM |
                  GDT_ACCESS_DATA | GDT_ACCESS_WRITE,
                  GDT_FLAG_GRANULARITY_4K | GDT_FLAG_SIZE_32BIT);
    outb(0x3F8, '4');
    
    /* User code segment - Non-conforming, Readable */
    gdt_set_entry(3, 0, 0xFFFFFFFF,
                  GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | GDT_ACCESS_SYSTEM |
                  GDT_ACCESS_CODE | GDT_ACCESS_READ,
                  GDT_FLAG_GRANULARITY_4K | GDT_FLAG_SIZE_32BIT);
    outb(0x3F8, '5');
    
    /* User data segment */
    gdt_set_entry(4, 0, 0xFFFFFFFF,
                  GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | GDT_ACCESS_SYSTEM |
                  GDT_ACCESS_DATA | GDT_ACCESS_WRITE,
                  GDT_FLAG_GRANULARITY_4K | GDT_FLAG_SIZE_32BIT);
    outb(0x3F8, '6');
    
    /* Initialize TSS */
    memset(&tss, 0, sizeof(tss));
    tss.ss0 = GDT_KERNEL_DATA;
    tss.io_bitmap_offset = sizeof(tss);
    outb(0x3F8, '7');
    
    /* TSS descriptor */
    gdt_set_entry(5, (u32)&tss, sizeof(tss) - 1,
                  GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | 0x09,  /* TSS type */
                  0);
    outb(0x3F8, '8');
    
    /* Load GDT */
    outb(0x3F8, 'L');
    __asm__ volatile("lgdt %0" : : "m"(gdt_descriptor));
    outb(0x3F8, '9');
    
    /* Reload all segment registers with new GDT values */
    outb(0x3F8, 'R');
    __asm__ volatile(
        "movw %0, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%fs\n\t"
        "movw %%ax, %%gs\n\t"
        "movw %%ax, %%ss\n\t"
        : : "i"(GDT_KERNEL_DATA) : "eax", "memory"
    );
    outb(0x3F8, 'A');
    
    /* Far jump to reload CS with kernel code segment */
    outb(0x3F8, 'J');
    __asm__ volatile(
        "ljmp %0, $1f\n\t"
        "1:\n\t"
        : : "i"(GDT_KERNEL_CODE) : "memory"
    );
    outb(0x3F8, 'B');
    
    /* Load TSS */
    outb(0x3F8, 'T');
    __asm__ volatile("ltr %0" : : "r"((u16)GDT_TSS));
    outb(0x3F8, 'C');
}

/* Set TSS stack for user mode */
void gdt_set_kernel_stack(u32 stack) {
    tss.esp0 = stack;
    tss.ss0 = GDT_KERNEL_DATA;
}

/* Get current TSS */
tss_t *gdt_get_tss(void) {
    return &tss;
}