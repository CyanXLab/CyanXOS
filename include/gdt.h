/*
 * CyanxOS - GDT (Global Descriptor Table) Driver
 */

#ifndef GDT_H
#define GDT_H

#include <cyanxos.h>

/* GDT selectors */
#define GDT_NULL_SELECTOR       0x00
#define GDT_KERNEL_CODE         0x08
#define GDT_KERNEL_DATA         0x10
#define GDT_USER_CODE           0x18
#define GDT_USER_DATA           0x20
#define GDT_TSS                 0x28

/* GDT access types */
#define GDT_ACCESS_PRESENT      0x80
#define GDT_ACCESS_RING0        0x00
#define GDT_ACCESS_RING1        0x20
#define GDT_ACCESS_RING2        0x40
#define GDT_ACCESS_RING3        0x60
#define GDT_ACCESS_SYSTEM       0x10  /* S bit: 1 for code/data, 0 for system */
#define GDT_ACCESS_CODE         0x08  /* bit 3: Code segment type */
#define GDT_ACCESS_DATA         0x00  /* bit 3: Data segment type */
#define GDT_ACCESS_CONFORMING   0x04  /* bit 2: Conforming (code) / Expand-down (data) */
#define GDT_ACCESS_READ         0x02  /* bit 1: Readable (code) / Writeable (data) */
#define GDT_ACCESS_WRITE        0x02  /* bit 1: Writeable (data) / Readable (code) */
#define GDT_ACCESS_EXEC         0x04  /* bit 2: Conforming (code) - legacy name */

/* GDT flags (in granularity byte, high nibble) */
#define GDT_FLAG_GRANULARITY_4K 0x80
#define GDT_FLAG_SIZE_32BIT     0x40

/* TSS structure */
typedef struct {
    u16 link;
    u16 link_reserved;
    u32 esp0;
    u16 ss0;
    u16 ss0_reserved;
    u32 esp1;
    u16 ss1;
    u16 ss1_reserved;
    u32 esp2;
    u16 ss2;
    u16 ss2_reserved;
    u16 cr3_reserved;
    u32 eip;
    u32 eflags;
    u32 eax, ecx, edx, ebx, esp, ebp, esi, edi;
    u16 es, cs, ss, ds, fs, gs;
    u16 ldtr_reserved;
    u16 io_bitmap_offset;
    u8 io_bitmap[256];
} __attribute__((packed)) tss_t;

/* Initialize GDT */
void gdt_init(void);

/* Set TSS */
void gdt_set_tss(u32 base, u32 limit);

/* Load TSS */
void load_tss(void);

/* Get current TSS */
tss_t *gdt_get_tss(void);

#endif /* GDT_H */