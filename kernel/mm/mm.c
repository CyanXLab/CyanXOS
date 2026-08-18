/*
 * CyanxOS - Memory Management Implementation
 */

#include <mm.h>
#include <arch/x86.h>
#include <string.h>
#include <vga.h>

/* Page table entry flags */
#define PTE_PRESENT    0x01
#define PTE_WRITABLE   0x02
#define PTE_USER       0x04
#define PTE_DIRTY      0x40

/* Page directory entry flags */
#define PDE_PRESENT    0x01
#define PDE_WRITABLE   0x02
#define PDE_USER       0x04
#define PDE_4MB        0x80  /* 4MB pages */

/* Kernel page directory - static allocation in BSS (within kernel image) */
u32 kernel_page_dir[1024] __attribute__((aligned(4096)));

/* Memory zones */
static zone_t zones[ZONE_MAX];

/* Page frame database */
static page_t *page_frames;
static u32 num_page_frames;

/* Page allocator state */
static struct {
    u32 heap_start;
    u32 heap_end;
    u32 heap_current;
} kmalloc_state;

/* Get page index from address */
static inline u32 PFN(u32 addr) {
    return addr >> PAGE_SHIFT;
}

/* Get address from page index */
static inline u32 PFN_TO_ADDR(u32 pfn) {
    return pfn << PAGE_SHIFT;
}

/* Initialize memory management */
void mm_init(u32 mmap_addr, u32 mmap_length) {
    (void)mmap_length;  /* Unused parameter */
    
    /* Parse memory map and calculate total memory */
    u32 total_memory = 0;
    u32 max_addr = 0;
    
    mmap_entry_t *entry = (mmap_entry_t *)mmap_addr;
    mmap_entry_t *end = (mmap_entry_t *)(mmap_addr + mmap_length);
    
    while (entry < end) {
        if (entry->type == MMAP_TYPE_AVAILABLE) {
            u32 start = entry->base_low;
            u32 length = entry->length_low;
            
            /* Skip memory below 1MB (reserved for kernel) */
            if (start < 0x100000) {
                if (start + length <= 0x100000) {
                    entry = (mmap_entry_t *)((u8 *)entry + entry->size + 4);
                    continue;
                }
                length -= (0x100000 - start);
                start = 0x100000;
            }
            
            total_memory += length;
            if (start + length > max_addr) {
                max_addr = start + length;
            }
        }
        entry = (mmap_entry_t *)((u8 *)entry + entry->size + 4);
    }
    
    /* Calculate number of page frames */
    num_page_frames = max_addr >> PAGE_SHIFT;
    
    /* Allocate page frame database */
    page_frames = (page_t *)(KERNEL_BASE + 0x100000);  /* Place after kernel */
    memset(page_frames, 0, num_page_frames * sizeof(page_t));
    
    /* Initialize zones */
    /* DMA zone: 0-16 MB (0-4096 pages) */
    zones[ZONE_DMA].start_pfn = 0;
    zones[ZONE_DMA].end_pfn = 4096;
    zones[ZONE_DMA].num_pages = 4096;
    zones[ZONE_DMA].pages = &page_frames[0];
    zones[ZONE_DMA].free_list = NULL;
    
    /* Normal zone: 16-896 MB */
    zones[ZONE_NORMAL].start_pfn = 4096;
    zones[ZONE_NORMAL].end_pfn = num_page_frames > 229376 ? 229376 : num_page_frames;
    zones[ZONE_NORMAL].num_pages = zones[ZONE_NORMAL].end_pfn - zones[ZONE_NORMAL].start_pfn;
    zones[ZONE_NORMAL].pages = &page_frames[4096];
    zones[ZONE_NORMAL].free_list = NULL;
    
    /* High zone: > 896 MB */
    if (num_page_frames > 229376) {
        zones[ZONE_HIGH].start_pfn = 229376;
        zones[ZONE_HIGH].end_pfn = num_page_frames;
        zones[ZONE_HIGH].num_pages = zones[ZONE_HIGH].end_pfn - zones[ZONE_HIGH].start_pfn;
        zones[ZONE_HIGH].pages = &page_frames[229376];
        zones[ZONE_HIGH].free_list = NULL;
    }
    
    /* Mark kernel pages as used */
    u32 kernel_end_pfn = PFN(KERNEL_BASE + 0x200000);  /* Assume 2MB kernel */
    for (u32 i = 0; i < kernel_end_pfn; i++) {
        page_frames[i].flags |= PAGE_FLAG_PRESENT;
        page_frames[i].count = 1;
    }
    
    /* Initialize free lists */
    for (u32 z = 0; z < ZONE_MAX; z++) {
        zones[z].free_pages = 0;
        for (u32 i = zones[z].start_pfn; i < zones[z].end_pfn; i++) {
            if (!(page_frames[i].flags & PAGE_FLAG_PRESENT)) {
                page_frames[i].next = zones[z].free_list;
                zones[z].free_list = &page_frames[i];
                zones[z].free_pages++;
            }
        }
    }
    
    /* Initialize kernel page directory - statically allocated in BSS */
    memset(kernel_page_dir, 0, sizeof(kernel_page_dir));
    
    /* Enable PSE (Page Size Extension) for 4MB pages */
    u32 cr4 = read_cr4();
    cr4 |= 0x00000010;  /* CR4.PSE */
    write_cr4(cr4);
    
    /* Identity map first 8MB using 4MB pages (covers kernel + kmalloc heap) */
    kernel_page_dir[0] = (0 << 22) | PDE_PRESENT | PDE_WRITABLE | PDE_4MB;
    kernel_page_dir[1] = (1 << 22) | PDE_PRESENT | PDE_WRITABLE | PDE_4MB;
    
    /* Map kernel at 3GB (0xC0000000) using 4MB pages */
    kernel_page_dir[768] = (0 << 22) | PDE_PRESENT | PDE_WRITABLE | PDE_4MB;  /* 0xC0000000 = 768 * 4MB */
    kernel_page_dir[769] = (1 << 22) | PDE_PRESENT | PDE_WRITABLE | PDE_4MB;  /* 0xC0400000 = 769 * 4MB */
    
    /* Load page directory */
    mm_load_page_table(kernel_page_dir);
    
    /* Enable paging */
    u32 cr0 = read_cr0();
    cr0 |= 0x80000000;
    write_cr0(cr0);
    
    /* Initialize kmalloc heap */
    kmalloc_state.heap_start = KERNEL_BASE + 0x300000;
    kmalloc_state.heap_end = KERNEL_BASE + 0x800000;
    kmalloc_state.heap_current = kmalloc_state.heap_start;
}

/* Allocate a physical page - returns physical address */
u32 mm_alloc_physical_page(void) {
    for (int z = ZONE_NORMAL; z >= ZONE_DMA; z--) {
        if (zones[z].free_list != NULL) {
            page_t *page = zones[z].free_list;
            zones[z].free_list = page->next;
            zones[z].free_pages--;
            
            page->flags |= PAGE_FLAG_PRESENT;
            page->count = 1;
            page->next = NULL;
            page->prev = NULL;
            
            return PFN_TO_ADDR(page - page_frames);
        }
    }
    return 0;  /* Out of memory */
}

/* Allocate a physical page - returns page_t pointer */
page_t *mm_alloc_page(void) {
    for (int z = ZONE_NORMAL; z >= ZONE_DMA; z--) {
        if (zones[z].free_list != NULL) {
            page_t *page = zones[z].free_list;
            zones[z].free_list = page->next;
            zones[z].free_pages--;
            
            page->flags |= PAGE_FLAG_PRESENT;
            page->count = 1;
            page->next = NULL;
            page->prev = NULL;
            
            return page;
        }
    }
    
    return NULL;  /* Out of memory */
}

/* Free a physical page */
void mm_free_page(page_t *page) {
    if (page == NULL) return;
    
    page->count--;
    if (page->count == 0) {
        page->flags &= ~PAGE_FLAG_PRESENT;
        
        /* Add back to appropriate zone's free list */
        u32 pfn = page - page_frames;
        for (int z = 0; z < ZONE_MAX; z++) {
            if (pfn >= zones[z].start_pfn && pfn < zones[z].end_pfn) {
                page->next = zones[z].free_list;
                zones[z].free_list = page;
                zones[z].free_pages++;
                break;
            }
        }
    }
}

/* Kernel malloc - simple bump allocator */
void *kmalloc(size_t size) {
    /* Align size to 8 bytes */
    size = ALIGN_UP(size, 8);
    
    /* Check if we have enough space */
    if (kmalloc_state.heap_current + size > kmalloc_state.heap_end) {
        /* Need to expand heap - allocate a physical page */
        u32 new_page = mm_alloc_physical_page();
        if (new_page == 0) {
            return NULL;  /* Out of memory */
        }
        kmalloc_state.heap_end += PAGE_SIZE;
    }
    
    void *ptr = (void *)kmalloc_state.heap_current;
    kmalloc_state.heap_current += size;
    
    return ptr;
}

/* Free kernel memory - currently not implemented (would need proper allocator) */
void kfree(void *ptr) {
    (void)ptr;  /* Unused parameter */
    
    /* For now, this is a no-op since we use a bump allocator */
    /* A proper implementation would use a slab or buddy allocator */
}

/* Get memory stats */
mm_stats_t mm_get_stats(void) {
    mm_stats_t stats;
    
    stats.total_pages = num_page_frames;
    stats.free_pages = 0;
    stats.used_pages = 0;
    
    for (int z = 0; z < ZONE_MAX; z++) {
        stats.free_pages += zones[z].free_pages;
    }
    
    stats.used_pages = stats.total_pages - stats.free_pages;
    
    return stats;
}

/* Load page table */
void mm_load_page_table(u32 *table) {
    write_cr3((u32)table);
}

/* Map virtual address to physical page */
void *mm_map_page(page_t *page, u32 virtual) {
    u32 dir_index = virtual >> 22;
    u32 table_index = (virtual >> 12) & 0x3FF;
    
    /* Get or create page table */
    u32 *page_dir = kernel_page_dir;
    u32 *page_table;
    
    if (!(page_dir[dir_index] & PDE_PRESENT)) {
        page_table = (u32 *)mm_alloc_page();
        memset(page_table, 0, PAGE_SIZE);
        page_dir[dir_index] = (u32)page_table | PDE_PRESENT | PDE_WRITABLE;
    } else {
        page_table = (u32 *)(page_dir[dir_index] & 0xFFFFF000);
    }
    
    /* Map the page */
    u32 physical = PFN_TO_ADDR(page - page_frames);
    page_table[table_index] = physical | PTE_PRESENT | PTE_WRITABLE;
    
    /* Invalidate TLB entry */
    invlpg((void *)virtual);
    
    page->virtual = virtual;
    
    return (void *)virtual;
}

/* Unmap virtual address */
void mm_unmap_page(u32 virtual) {
    u32 dir_index = virtual >> 22;
    u32 table_index = (virtual >> 12) & 0x3FF;
    
    u32 *page_dir = kernel_page_dir;
    if (!(page_dir[dir_index] & PDE_PRESENT)) {
        return;
    }
    
    u32 *page_table = (u32 *)(page_dir[dir_index] & 0xFFFFF000);
    page_table[table_index] = 0;
    
    /* Invalidate TLB entry */
    invlpg((void *)virtual);
}

/* Get physical address from virtual */
void *mm_get_physical(u32 virtual) {
    u32 dir_index = virtual >> 22;
    u32 table_index = (virtual >> 12) & 0x3FF;
    
    u32 *page_dir = kernel_page_dir;
    if (!(page_dir[dir_index] & PDE_PRESENT)) {
        return NULL;
    }
    
    u32 *page_table = (u32 *)(page_dir[dir_index] & 0xFFFFF000);
    if (!(page_table[table_index] & PTE_PRESENT)) {
        return NULL;
    }
    
    return (void *)(page_table[table_index] & 0xFFFFF000);
}