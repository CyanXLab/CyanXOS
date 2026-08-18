/*
 * CyanxOS - Memory Management Header
 */

#ifndef MM_H
#define MM_H

#include <cyanxos.h>

/* Memory map entry */
typedef struct {
    u32 size;
    u32 base_low;
    u32 base_high;
    u32 length_low;
    u32 length_high;
    u32 type;
} __attribute__((packed)) mmap_entry_t;

/* Memory types */
#define MMAP_TYPE_AVAILABLE     1
#define MMAP_TYPE_RESERVED      2
#define MMAP_TYPE_ACPI_RECLAIM  3
#define MMAP_TYPE_NVS           4
#define MMAP_TYPE_UNUSABLE      5

/* Page flags */
#define PAGE_FLAG_PRESENT   0x01
#define PAGE_FLAG_WRITABLE  0x02
#define PAGE_FLAG_USER      0x04
#define PAGE_FLAG_WRITTEN   0x20
#define PAGE_FLAG_DIRTY     0x40

/* Memory zone types */
typedef enum {
    ZONE_DMA,     /* DMA zone: 0-16 MB */
    ZONE_NORMAL,  /* Normal zone: 16-896 MB */
    ZONE_HIGH,    /* High memory: > 896 MB */
    ZONE_MAX
} zone_type_t;

/* Page structure */
typedef struct page {
    u32 flags;
    u32 count;          /* Reference count */
    u32 virtual;        /* Virtual address if mapped */
    struct page *next;  /* Next page in list */
    struct page *prev;  /* Previous page in list */
} page_t;

/* Memory zone */
typedef struct {
    page_t *pages;
    u32 num_pages;
    u32 free_pages;
    u32 start_pfn;      /* Start page frame number */
    u32 end_pfn;        /* End page frame number */
    page_t *free_list;  /* Free pages list */
} zone_t;

/* Memory stats */
typedef struct {
    u32 total_pages;
    u32 free_pages;
    u32 used_pages;
    u32 kernel_pages;
    u32 user_pages;
} mm_stats_t;

/* Initialize memory management */
void mm_init(u32 mmap_addr, u32 mmap_length);

/* Kernel page directory (defined in mm.c) */
extern u32 kernel_page_dir[1024];

/* Physical memory allocation */
void *kmalloc(size_t size);
void *kmalloc_aligned(size_t size, u32 align);
void kfree(void *ptr);

/* Page allocation */
page_t *mm_alloc_page(void);
page_t *mm_alloc_pages(u32 num);
void mm_free_page(page_t *page);
void mm_free_pages(page_t *pages, u32 num);

/* Virtual memory */
void *mm_map_page(page_t *page, u32 virtual);
void mm_unmap_page(u32 virtual);
void *mm_get_physical(u32 virtual);

/* Page table management */
void mm_create_page_table(u32 *table);
void mm_load_page_table(u32 *table);

/* Memory stats */
mm_stats_t mm_get_stats(void);

/* Memory utilities */
void *mm_copy_page(void *dest, void *src);
void mm_zero_page(void *page);

/* Buddy allocator for large allocations */
void *mm_buddy_alloc(u32 order);
void mm_buddy_free(void *ptr, u32 order);

/* Slab allocator for small objects */
void *mm_slab_alloc(size_t size);
void mm_slab_free(void *ptr);

#endif /* MM_H */