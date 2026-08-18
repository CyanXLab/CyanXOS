/*
 * CyanxOS - x86 CPU Functions Implementation
 */

#include <arch/x86.h>
#include <string.h>
#include <stdint.h>

/* CPU information storage */
static cpu_info_t cpu_info;

/* Initialize CPU */
void cpu_init(void) {
    /* Detect CPU features */
    cpu_detect_features(&cpu_info);
}

/* Detect CPU features using CPUID */
void cpu_detect_features(cpu_info_t *info) {
    u32 eax, ebx, ecx, edx;
    
    /* Get vendor string */
    __asm__ __volatile__ (
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0)
    );
    
    /* Vendor string is in ebx, edx, ecx */
    *(u32*)(info->vendor + 0) = ebx;
    *(u32*)(info->vendor + 4) = edx;
    *(u32*)(info->vendor + 8) = ecx;
    info->vendor[12] = '\0';
    
    /* Get processor info */
    __asm__ __volatile__ (
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(1)
    );
    
    info->family = (eax >> 8) & 0xF;
    info->model = (eax >> 4) & 0xF;
    info->stepping = eax & 0xF;
    info->features = edx;
    info->ext_features = ecx;
    
    /* Get cache line size from ebx */
    info->cache_line_size = (ebx >> 8) & 0xFF;
    
    /* Try to get brand string */
    __asm__ __volatile__ (
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0x80000000)
    );
    
    if (eax >= 0x80000004) {
        /* Get brand string parts */
        u32 *brand = (u32*)info->brand;
        
        __asm__ __volatile__ (
            "cpuid"
            : "=a"(brand[0]), "=b"(brand[1]), "=c"(brand[2]), "=d"(brand[3])
            : "a"(0x80000002)
        );
        
        __asm__ __volatile__ (
            "cpuid"
            : "=a"(brand[4]), "=b"(brand[5]), "=c"(brand[6]), "=d"(brand[7])
            : "a"(0x80000003)
        );
        
        __asm__ __volatile__ (
            "cpuid"
            : "=a"(brand[8]), "=b"(brand[9]), "=c"(brand[10]), "=d"(brand[11])
            : "a"(0x80000004)
        );
        
        info->brand[48] = '\0';
    } else {
        info->brand[0] = '\0';
    }
}

/* Get CPU vendor string */
void cpu_get_vendor(char *vendor) {
    memcpy(vendor, cpu_info.vendor, 13);
}

/* Halt CPU */
void cpu_halt(void) {
    __asm__ __volatile__ ("cli; hlt");
}

/* Enable interrupts */
void cpu_enable_interrupts(void) {
    __asm__ __volatile__ ("sti");
}

/* Disable interrupts */
void cpu_disable_interrupts(void) {
    __asm__ __volatile__ ("cli");
}