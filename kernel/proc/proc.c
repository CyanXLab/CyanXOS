/*
 * CyanxOS - Process Management Implementation
 */

#include <proc.h>
#include <mm.h>
#include <string.h>
#include <timer.h>
#include <vga.h>
#include <gdt.h>
#include <arch/x86.h>

/* External assembly functions */
extern void context_switch(thread_t *prev, thread_t *next);
extern void load_thread_context(thread_t *thread);

/* Forward declarations */
void thread_exit(void);

/* Process table */
proc_t *proc_table[PROC_MAX];
static thread_t *thread_table[THREAD_MAX];

/* Current running process */
static proc_t *current_proc = NULL;
static thread_t *current_thread = NULL;

/* Ready queue */
static struct {
    thread_t *head;
    thread_t *tail;
    u32 count;
} ready_queue = {NULL, NULL, 0};

/* Forward declarations */
static void scheduler_add_thread(thread_t *thread);

/* Process ID allocator */
static u32 next_pid = 1;
static u32 next_tid = 1;

/* Time slice in milliseconds */
#define TIME_SLICE_DEFAULT 100
#define TIME_SLICE_REALTIME 50
#define TIME_SLICE_HIGH     80
#define TIME_SLICE_NORMAL   100
#define TIME_SLICE_LOW      150
#define TIME_SLICE_IDLE     500

/* Initialize process management */
void proc_init(void) {
    /* Clear process table */
    memset(proc_table, 0, sizeof(proc_table));
    memset(thread_table, 0, sizeof(thread_table));
    
    /* Initialize current process pointer */
    current_proc = NULL;
    current_thread = NULL;
    
    /* Initialize ready queue */
    ready_queue.head = NULL;
    ready_queue.tail = NULL;
    ready_queue.count = 0;
}

/* Allocate process ID */
u32 proc_alloc_pid(void) {
    for (u32 i = 1; i < PROC_MAX; i++) {
        if (proc_table[i] == NULL) {
            next_pid = i + 1;
            return i;
        }
    }
    return 0;  /* No available PID */
}

/* Free process ID */
void proc_free_pid(u32 pid) {
    if (pid > 0 && pid < PROC_MAX) {
        proc_table[pid] = NULL;
    }
}

/* Allocate thread ID */
static u32 thread_alloc_tid(void) {
    for (u32 i = 1; i < THREAD_MAX; i++) {
        if (thread_table[i] == NULL) {
            next_tid = i + 1;
            return i;
        }
    }
    return 0;  /* No available TID */
}

/* Get time slice for priority */
static u32 get_time_slice(proc_priority_t priority) {
    switch (priority) {
    case PRIORITY_REALTIME: return TIME_SLICE_REALTIME;
    case PRIORITY_HIGH:     return TIME_SLICE_HIGH;
    case PRIORITY_NORMAL:   return TIME_SLICE_NORMAL;
    case PRIORITY_LOW:      return TIME_SLICE_LOW;
    case PRIORITY_IDLE:     return TIME_SLICE_IDLE;
    default:                return TIME_SLICE_NORMAL;
    }
}

/* Create process */
proc_t *proc_create(const char *name, u32 entry_point) {
    /* Allocate PID */
    u32 pid = proc_alloc_pid();
    if (pid == 0) {
        return NULL;
    }
    
    /* Allocate process structure */
    proc_t *proc = (proc_t *)kmalloc(sizeof(proc_t));
    if (proc == NULL) {
        return NULL;
    }
    
    memset(proc, 0, sizeof(proc_t));
    
    /* Initialize process */
    proc->pid = pid;
    proc->parent_pid = current_proc ? current_proc->pid : 0;
    strncpy(proc->name, name, PROC_NAME_LEN - 1);
    proc->name[PROC_NAME_LEN - 1] = '\0';
    proc->state = PROC_STATE_EMBRYO;
    proc->priority = PRIORITY_NORMAL;
    
    /* Allocate page directory */
    u32 *page_dir = (u32 *)mm_alloc_page();
    if (page_dir == NULL) {
        kfree(proc);
        proc_free_pid(pid);
        return NULL;
    }
    memset(page_dir, 0, PAGE_SIZE);
    proc->page_dir = (u32)page_dir;
    
    /* Copy kernel page directory entries */
    extern u32 kernel_page_dir[1024];
    u32 *pd = (u32 *)mm_alloc_page();
    if (pd == NULL) {
        kfree(proc);
        proc_free_pid(pid);
        return NULL;
    }
    memset(pd, 0, PAGE_SIZE);
    proc->page_dir = (u32)pd;
    
    /* Copy kernel page directory entries */
    for (u32 i = 256; i < 1024; i++) {
        pd[i] = kernel_page_dir[i];
    }
    
    /* Allocate stack */
    page_t *stack_page = mm_alloc_page();
    if (stack_page == NULL) {
        mm_free_page((page_t *)page_dir);
        kfree(proc);
        proc_free_pid(pid);
        return NULL;
    }
    
    u32 stack_virtual = USER_BASE + 0x1000 * pid;  /* Unique stack location */
    mm_map_page(stack_page, stack_virtual);
    proc->stack_top = stack_virtual + PAGE_SIZE;
    
    /* Create main thread */
    thread_t *thread = thread_create(proc, entry_point, PROC_STACK_SIZE);
    if (thread == NULL) {
        mm_free_page(stack_page);
        mm_free_page((page_t *)page_dir);
        kfree(proc);
        proc_free_pid(pid);
        return NULL;
    }
    
    proc->main_thread = thread;
    proc->threads = thread;
    proc->num_threads = 1;
    
    /* Initialize file descriptors */
    proc->next_fd = 0;
    for (int i = 0; i < PROC_MAX_OPEN; i++) {
        proc->file_desc[i].file = NULL;
        proc->file_desc[i].flags = 0;
        proc->file_desc[i].offset = 0;
    }
    
    /* Add to process table */
    proc_table[pid] = proc;
    
    /* Add thread to ready queue */
    thread->state = THREAD_STATE_RUNNING;
    scheduler_add_thread(thread);
    
    return proc;
}

/* Create init process */
proc_t *proc_create_init(void) {
    /* Allocate PID */
    u32 pid = proc_alloc_pid();
    if (pid == 0) {
        return NULL;
    }
    
    /* Allocate process structure */
    proc_t *init = (proc_t *)kmalloc(sizeof(proc_t));
    if (init == NULL) {
        return NULL;
    }
    
    memset(init, 0, sizeof(proc_t));
    
    /* Initialize process */
    init->pid = 1;
    init->parent_pid = 0;
    strncpy(init->name, "init", PROC_NAME_LEN - 1);
    init->state = PROC_STATE_RUNNING;
    init->priority = PRIORITY_HIGH;
    
    /* Use kernel page directory for init process (runs in kernel mode) */
    extern u32 kernel_page_dir[1024];
    init->page_dir = (u32)kernel_page_dir;
    
    /* Use kernel stack area for init */
    init->stack_top = 0x100000 + 0x4000;  /* Stack in low memory */
    
    /* Create main thread with shell_start as entry */
    extern void shell_start(void);
    thread_t *thread = thread_create(init, (u32)shell_start, PROC_STACK_SIZE);
    if (thread == NULL) {
        kfree(init);
        proc_free_pid(pid);
        return NULL;
    }
    
    init->main_thread = thread;
    init->threads = thread;
    init->num_threads = 1;
    
    /* Add to process table */
    proc_table[1] = init;
    
    /* Set as current process */
    current_proc = init;
    current_thread = thread;
    
    return init;
}

/* Create thread */
thread_t *thread_create(proc_t *proc, u32 entry_point, u32 stack_size) {
    /* Allocate TID */
    u32 tid = thread_alloc_tid();
    if (tid == 0) {
        return NULL;
    }
    
    /* Allocate thread structure */
    thread_t *thread = (thread_t *)kmalloc(sizeof(thread_t));
    if (thread == NULL) {
        return NULL;
    }
    
    memset(thread, 0, sizeof(thread_t));
    
    /* Initialize thread */
    thread->tid = tid;
    thread->pid = proc->pid;
    strncpy(thread->name, proc->name, THREAD_NAME_LEN - 1);
    thread->state = THREAD_STATE_CREATED;
    thread->priority = proc->priority;
    thread->time_slice = get_time_slice(proc->priority);
    
    /* Setup initial stack */
    thread->stack_size = stack_size;
    thread->stack_top = proc->stack_top;
    thread->esp = thread->stack_top - sizeof(cpu_state_t);
    thread->ebp = thread->esp;
    
    /* Setup initial CPU state */
    cpu_state_t *state = (cpu_state_t *)thread->esp;
    memset(state, 0, sizeof(cpu_state_t));
    state->eip = entry_point;
    state->cs = GDT_KERNEL_CODE;
    state->eflags = 0x202;  /* Interrupts enabled */
    state->ds = GDT_KERNEL_DATA;
    state->es = GDT_KERNEL_DATA;
    state->fs = GDT_KERNEL_DATA;
    state->gs = GDT_KERNEL_DATA;
    state->ss = GDT_KERNEL_DATA;
    
    /* Add to thread table */
    thread_table[tid] = thread;
    
    return thread;
}

/* Get current process */
proc_t *proc_current(void) {
    return current_proc;
}

/* Get current thread */
thread_t *thread_current(void) {
    return current_thread;
}

/* Add thread to ready queue */
void scheduler_add_thread(thread_t *thread) {
    thread->next = NULL;
    thread->prev = ready_queue.tail;
    
    if (ready_queue.tail != NULL) {
        ready_queue.tail->next = thread;
    } else {
        ready_queue.head = thread;
    }
    
    ready_queue.tail = thread;
    ready_queue.count++;
}

/* Remove thread from ready queue */
void scheduler_remove_thread(thread_t *thread) {
    if (thread->prev != NULL) {
        thread->prev->next = thread->next;
    } else {
        ready_queue.head = thread->next;
    }
    
    if (thread->next != NULL) {
        thread->next->prev = thread->prev;
    } else {
        ready_queue.tail = thread->prev;
    }
    
    ready_queue.count--;
}

/* Scheduler tick - called by timer */
void scheduler_tick(void) {
    if (current_thread == NULL) {
        return;
    }
    
    current_thread->time_slice--;
    
    if (current_thread->time_slice <= 0) {
        /* Time slice expired, switch to next thread */
        current_thread->time_slice = get_time_slice(current_thread->priority);
        scheduler_add_thread(current_thread);
        scheduler_switch();
    }
}

/* Context switch */
void scheduler_switch(void) {
    if (ready_queue.head == NULL) {
        return;  /* No runnable threads */
    }
    
    /* Get next thread */
    thread_t *next = ready_queue.head;
    scheduler_remove_thread(next);
    
    thread_t *prev = current_thread;
    
    if (prev != NULL) {
        /* Save current thread context */
        /* This would be done in assembly during the actual switch */
    }
    
    /* Switch to next thread */
    current_thread = next;
    current_proc = proc_table[next->pid];
    
    /* Load thread context */
    if (prev != NULL) {
        /* Actual context switch in assembly */
        context_switch(prev, next);
    } else {
        /* First thread */
        load_thread_context(next);
    }
}

/* Yield current thread */
void proc_yield(void) {
    if (current_thread == NULL) {
        return;
    }
    
    scheduler_add_thread(current_thread);
    scheduler_switch();
}

/* Sleep process */
void proc_sleep(u32 ms) {
    if (current_thread == NULL) {
        return;
    }
    
    current_thread->state = THREAD_STATE_SLEEPING;
    
    /* Add to wait queue with wakeup time */
    current_thread->time_slice = timer_get_ticks() + ms;
    
    scheduler_switch();
}

/* Wake process */
void proc_wake(proc_t *proc) {
    if (proc == NULL || proc->main_thread == NULL) {
        return;
    }
    
    thread_t *thread = proc->main_thread;
    if (thread->state == THREAD_STATE_SLEEPING) {
        thread->state = THREAD_STATE_RUNNING;
        scheduler_add_thread(thread);
    }
}

/* Context switch implementation (assembly) */
// Implemented in context.asm

/* Get process by PID */
proc_t *proc_get(u32 pid) {
    if (pid > 0 && pid < PROC_MAX) {
        return proc_table[pid];
    }
    return NULL;
}

/* Find process by name */
proc_t *proc_find(const char *name) {
    for (u32 i = 1; i < PROC_MAX; i++) {
        if (proc_table[i] != NULL) {
            if (strcmp(proc_table[i]->name, name) == 0) {
                return proc_table[i];
            }
        }
    }
    return NULL;
}

/* Thread exit function */
void thread_exit(void) {
    if (current_thread == NULL) {
        return;
    }
    
    /* Mark thread as terminated */
    current_thread->state = THREAD_STATE_STOPPED;
    
    /* Remove from scheduler */
    scheduler_remove_thread(current_thread);
    
    /* Switch to next thread */
    scheduler_switch();
    
    /* Should never reach here */
    kernel_panic("thread_exit returned");
}