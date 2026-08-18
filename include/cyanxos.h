/*
 * CyanxOS - Main Kernel Header
 * Production-grade Operating System
 */

#ifndef CYANXOS_H
#define CYANXOS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Version information */
#define CYANXOS_VERSION_MAJOR 1
#define CYANXOS_VERSION_MINOR 0
#define CYANXOS_VERSION_PATCH 0
#define CYANXOS_VERSION_STRING "1.0.0"

/* Architecture definitions */
#define ARCH_X86 1

/* Memory definitions */
#define PAGE_SIZE       4096
#define PAGE_SHIFT      12
#define KERNEL_BASE     0x100000
#define USER_BASE       0x200000
#define KERNEL_STACK    0x80000

/* Multiboot definitions */
#define MULTIBOOT_MAGIC         0x1BADB002
#define MULTIBOOT_PAGE_ALIGN    0x00000001
#define MULTIBOOT_MEMORY_INFO   0x00000002
#define MULTIBOOT_FLAGS         (MULTIBOOT_PAGE_ALIGN | MULTIBOOT_MEMORY_INFO)

/* Standard type definitions */
typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;
typedef int8_t      i8;
typedef int16_t     i16;
typedef int32_t     i32;
typedef int64_t     i64;

typedef size_t      usize;
typedef ssize_t     isize;

typedef uintptr_t   uptr;
typedef intptr_t   iptr;

/* CPU state structure */
typedef struct cpu_state {
    u32 gs, fs, es, ds;      /* Segment registers */
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax; /* General purpose */
    u32 int_no, err_code;    /* Interrupt info */
    u32 eip, cs, eflags;     /* Saved context */
    u32 useresp, ss;         /* User stack if privilege change */
} cpu_state_t;

/* Process states */
typedef enum {
    PROC_STATE_UNUSED,
    PROC_STATE_EMBRYO,
    PROC_STATE_SLEEPING,
    PROC_STATE_RUNNABLE,
    PROC_STATE_RUNNING,
    PROC_STATE_ZOMBIE
} proc_state_t;

/* Forward declarations */
struct process;
struct thread;
struct file;
struct inode;
struct superblock;

/* Kernel main functions */
void kernel_main(uint32_t magic, uint32_t addr);
void kernel_panic(const char *msg) __attribute__((noreturn));

/* Utility macros */
#define ARRAY_SIZE(arr)     (sizeof(arr) / sizeof((arr)[0]))
#define ALIGN_UP(x, align)   (((x) + ((align) - 1)) & ~((align) - 1))
#define ALIGN_DOWN(x, align) ((x) & ~((align) - 1))
#define MIN(a, b)           ((a) < (b) ? (a) : (b))
#define MAX(a, b)           ((a) > (b) ? (a) : (b))

/* Bit manipulation */
#define BIT(n)              (1U << (n))
#define SETBIT(x, n)        ((x) |= BIT(n))
#define CLEARBIT(x, n)      ((x) &= ~BIT(n))
#define TESTBIT(x, n)       (((x) & BIT(n)) != 0)

/* Memory barrier */
#define barrier()           __asm__ __volatile__("" ::: "memory")

/* Debug assertions */
#ifdef DEBUG
#define ASSERT(cond) \
    do { \
        if (!(cond)) { \
            kernel_panic("Assertion failed: " #cond); \
        } \
    } while (0)
#else
#define ASSERT(cond) ((void)0)
#endif

/* Compile-time checks */
#define STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)

/* Export symbols */
#define EXPORT_SYMBOL(sym)  __asm__(".globl " #sym)

/* Interrupt context helper */
#define SAVE_CONTEXT() \
    __asm__ __volatile__ ( \
        "pushal\n" \
        "pushl %%ds\n" \
        "pushl %%es\n" \
        "pushl %%fs\n" \
        "pushl %%gs\n" \
        : : : "memory" \
    )

#define RESTORE_CONTEXT() \
    __asm__ __volatile__ ( \
        "popl %%gs\n" \
        "popl %%fs\n" \
        "popl %%es\n" \
        "popl %%ds\n" \
        "popal\n" \
        : : : "memory" \
    )

#endif /* CYANXOS_H */