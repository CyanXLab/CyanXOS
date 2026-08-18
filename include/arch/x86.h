/*
 * CyanxOS - CPU Definitions for x86 Architecture
 */

#ifndef ARCH_X86_H
#define ARCH_X86_H

#include <cyanxos.h>

/* CPU Feature Flags */
#define CPU_FEATURE_FPU         BIT(0)
#define CPU_FEATURE_VME         BIT(1)
#define CPU_FEATURE_DE          BIT(2)
#define CPU_FEATURE_PSE         BIT(3)
#define CPU_FEATURE_TSC         BIT(4)
#define CPU_FEATURE_MSR         BIT(5)
#define CPU_FEATURE_PAE         BIT(6)
#define CPU_FEATURE_MCE         BIT(7)
#define CPU_FEATURE_CX8         BIT(8)
#define CPU_FEATURE_APIC        BIT(9)
#define CPU_FEATURE_SEP         BIT(11)
#define CPU_FEATURE_MTRR        BIT(12)
#define CPU_FEATURE_PGE         BIT(13)
#define CPU_FEATURE_MCA         BIT(14)
#define CPU_FEATURE_CMOV        BIT(15)
#define CPU_FEATURE_PAT         BIT(16)
#define CPU_FEATURE_PSE36       BIT(17)
#define CPU_FEATURE_PSN         BIT(18)
#define CPU_FEATURE_CLFSH        BIT(19)
#define CPU_FEATURE_DS          BIT(21)
#define CPU_FEATURE_ACPI        BIT(22)
#define CPU_FEATURE_MMX         BIT(23)
#define CPU_FEATURE_FXSR        BIT(24)
#define CPU_FEATURE_SSE         BIT(25)
#define CPU_FEATURE_SSE2        BIT(26)
#define CPU_FEATURE_SS          BIT(27)
#define CPU_FEATURE_HTT         BIT(28)
#define CPU_FEATURE_TM          BIT(29)
#define CPU_FEATURE_PBE         BIT(31)

/* Extended Features */
#define CPU_EXT_SSE3            BIT(0)
#define CPU_EXT_PCLMULQDQ       BIT(1)
#define CPU_EXT_DTES64          BIT(2)
#define CPU_EXT_MONITOR         BIT(3)
#define CPU_EXT_DS_CPL          BIT(4)
#define CPU_EXT_VMX             BIT(5)
#define CPU_EXT_SMX             BIT(6)
#define CPU_EXT_EST             BIT(7)
#define CPU_EXT_TM2             BIT(8)
#define CPU_EXT_SSSE3           BIT(9)
#define CPU_EXT_CID             BIT(10)
#define CPU_EXT_FMA             BIT(12)
#define CPU_EXT_CX16            BIT(13)
#define CPU_EXT_XTPR            BIT(14)
#define CPU_EXT_PDCM            BIT(15)
#define CPU_EXT_PCID            BIT(17)
#define CPU_EXT_DCA             BIT(18)
#define CPU_EXT_SSE4_1          BIT(19)
#define CPU_EXT_SSE4_2          BIT(20)
#define CPU_EXT_X2APIC          BIT(21)
#define CPU_EXT_MOVBE           BIT(22)
#define CPU_EXT_POPCNT          BIT(23)
#define CPU_EXT_TSC_DEADLINE    BIT(24)
#define CPU_EXT_AES             BIT(25)
#define CPU_EXT_XSAVE           BIT(26)
#define CPU_EXT_OSXSAVE         BIT(27)
#define CPU_EXT_AVX             BIT(28)
#define CPU_EXT_F16C            BIT(29)
#define CPU_EXT_RDRAND          BIT(30)

/* CPUID Functions */
#define CPUID_VENDOR            0x00000000
#define CPUID_FEATURES          0x00000001
#define CPUID_CACHE             0x00000002
#define CPUID_SERIAL            0x00000003
#define CPUID_EXT_FEATURES      0x00000007

/* Port I/O */
static inline void outb(u16 port, u8 val) {
    __asm__ __volatile__ ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline void outw(u16 port, u16 val) {
    __asm__ __volatile__ ("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline void outl(u16 port, u32 val) {
    __asm__ __volatile__ ("outl %0, %1" : : "a"(val), "Nd"(port));
}

static inline u8 inb(u16 port) {
    u8 ret;
    __asm__ __volatile__ ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline u16 inw(u16 port) {
    u16 ret;
    __asm__ __volatile__ ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline u32 inl(u16 port) {
    u32 ret;
    __asm__ __volatile__ ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* Port I/O delays */
static inline void io_wait(void) {
    outb(0x80, 0);
}

/* CPUID */
typedef struct {
    u32 eax;
    u32 ebx;
    u32 ecx;
    u32 edx;
} cpuid_result_t;

static inline void cpuid(u32 leaf, cpuid_result_t *result) {
    __asm__ __volatile__ (
        "cpuid"
        : "=a"(result->eax), "=b"(result->ebx), "=c"(result->ecx), "=d"(result->edx)
        : "a"(leaf)
    );
}

/* Control Registers */
static inline u32 read_cr0(void) {
    u32 val;
    __asm__ __volatile__ ("mov %%cr0, %0" : "=r"(val));
    return val;
}

static inline void write_cr0(u32 val) {
    __asm__ __volatile__ ("mov %0, %%cr0" : : "r"(val));
}

static inline u32 read_cr2(void) {
    u32 val;
    __asm__ __volatile__ ("mov %%cr2, %0" : "=r"(val));
    return val;
}

static inline u32 read_cr3(void) {
    u32 val;
    __asm__ __volatile__ ("mov %%cr3, %0" : "=r"(val));
    return val;
}

static inline void write_cr3(u32 val) {
    __asm__ __volatile__ ("mov %0, %%cr3" : : "r"(val));
}

static inline u32 read_cr4(void) {
    u32 val;
    __asm__ __volatile__ ("mov %%cr4, %0" : "=r"(val));
    return val;
}

static inline void write_cr4(u32 val) {
    __asm__ __volatile__ ("mov %0, %%cr4" : : "r"(val));
}

/* Model-Specific Registers */
static inline u64 read_msr(u32 msr) {
    u32 low, high;
    __asm__ __volatile__ (
        "rdmsr"
        : "=a"(low), "=d"(high)
        : "c"(msr)
    );
    return ((u64)high << 32) | low;
}

static inline void write_msr(u32 msr, u64 val) {
    __asm__ __volatile__ (
        "wrmsr"
        :
        : "a"((u32)val), "d"((u32)(val >> 32)), "c"(msr)
    );
}

/* CPU Information */
typedef struct {
    char vendor[13];
    char brand[49];
    u32 family;
    u32 model;
    u32 stepping;
    u32 features;
    u32 ext_features;
    u32 cache_line_size;
    u32 tsc_frequency;
} cpu_info_t;

/* CPU Functions */
void cpu_init(void);
void cpu_detect_features(cpu_info_t *info);
void cpu_get_vendor(char *vendor);
void cpu_halt(void);
void cpu_enable_interrupts(void);
void cpu_disable_interrupts(void);

/* Interrupt flag management */
static inline bool interrupts_enabled(void) {
    u64 flags;
    __asm__ __volatile__ ("pushf; pop %0" : "=rm"(flags));
    return (flags & 0x200) != 0;
}

/* Halt CPU */
static inline void halt(void) {
    __asm__ __volatile__ ("hlt");
}

/* Spin loop hint */
static inline void spin_hint(void) {
    __asm__ __volatile__ ("pause");
}

/* Invalidate TLB entry */
static inline void invlpg(void *addr) {
    __asm__ __volatile__ ("invlpg (%0)" : : "r"(addr) : "memory");
}

/* Memory fence */
static inline void mfence(void) {
    __asm__ __volatile__ ("mfence" ::: "memory");
}

/* Read Time Stamp Counter */
static inline u64 rdtsc(void) {
    u32 low, high;
    __asm__ __volatile__ ("rdtsc" : "=a"(low), "=d"(high));
    return ((u64)high << 32) | low;
}

/* Interrupt stub macros */
#define INT_IRQ0    32
#define INT_IRQ1    33
#define INT_IRQ2    34
#define INT_IRQ3    35
#define INT_IRQ4    36
#define INT_IRQ5    37
#define INT_IRQ6    38
#define INT_IRQ7    39
#define INT_IRQ8    40
#define INT_IRQ9    41
#define INT_IRQ10   42
#define INT_IRQ11   43
#define INT_IRQ12   44
#define INT_IRQ13   45
#define INT_IRQ14   46
#define INT_IRQ15   47

#endif /* ARCH_X86_H */