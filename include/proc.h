/*
 * CyanxOS - Process Management Header
 */

#ifndef PROC_H
#define PROC_H

#include <cyanxos.h>

/* Process limits */
#define PROC_NAME_LEN   32
#define PROC_MAX_FILES  128
#define PROC_MAX_OPEN   256
#define PROC_STACK_SIZE PAGE_SIZE
#define PROC_MAX        256

/* Thread limits */
#define THREAD_NAME_LEN 32
#define THREAD_MAX      1024

/* Process states - defined in cyanxos.h */
/* proc_state_t already defined in cyanxos.h */

/* Thread states */
typedef enum {
    THREAD_STATE_UNUSED = 0,
    THREAD_STATE_CREATED,
    THREAD_STATE_RUNNING,
    THREAD_STATE_SLEEPING,
    THREAD_STATE_STOPPED,
    THREAD_STATE_BLOCKED
} thread_state_t;

/* Process priority */
typedef enum {
    PRIORITY_IDLE = 0,
    PRIORITY_LOW = 1,
    PRIORITY_NORMAL = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_REALTIME = 4
} proc_priority_t;

/* File descriptor structure */
typedef struct {
    struct file *file;
    u32 flags;
    u32 offset;
} fd_t;

/* Process structure */
typedef struct process {
    u32 pid;                    /* Process ID */
    u32 parent_pid;             /* Parent process ID */
    char name[PROC_NAME_LEN];   /* Process name */
    proc_state_t state;         /* Process state */
    proc_priority_t priority;   /* Process priority */
    
    /* Memory */
    u32 page_dir;               /* Page directory address */
    u32 heap_start;             /* Heap start address */
    u32 heap_end;               /* Heap end address */
    u32 stack_top;              /* Stack top address */
    
    /* Threads */
    struct thread *threads;     /* Thread list */
    struct thread *main_thread; /* Main thread */
    u32 num_threads;            /* Number of threads */
    
    /* File system */
    fd_t file_desc[PROC_MAX_OPEN];  /* File descriptors */
    u32 next_fd;                /* Next available fd */
    struct inode *cwd;          /* Current working directory */
    
    /* Signals */
    u32 pending_signals;
    u32 signal_mask;
    
    /* CPU state */
    cpu_state_t saved_state;    /* Saved CPU state */
    
    /* Statistics */
    u32 cpu_time;               /* Total CPU time used */
    u32 start_time;             /* Start time */
    
    /* Scheduling */
    struct process *next;       /* Next process in list */
    struct process *prev;       /* Previous process in list */
} proc_t;

/* Thread structure */
typedef struct thread {
    u32 tid;                    /* Thread ID */
    u32 pid;                    /* Process ID */
    char name[THREAD_NAME_LEN]; /* Thread name */
    thread_state_t state;       /* Thread state */
    
    /* CPU context */
    u32 eip;                    /* Instruction pointer */
    u32 esp;                    /* Stack pointer */
    u32 ebp;                    /* Base pointer */
    u32 eflags;                 /* Flags */
    
    /* Stack */
    u32 stack_top;              /* Stack top address */
    u32 stack_size;             /* Stack size */
    
    /* Scheduler */
    u32 time_slice;             /* Remaining time slice */
    u32 priority;               /* Thread priority */
    struct thread *next;        /* Next thread */
    struct thread *prev;        /* Previous thread */
} thread_t;

/* Process table */
extern proc_t *proc_table[PROC_MAX];

/* Initialize process management */
void proc_init(void);

/* Create process */
proc_t *proc_create(const char *name, u32 entry_point);
proc_t *proc_create_user(const char *name, u32 entry_point);
proc_t *proc_create_init(void);

/* Destroy process */
void proc_destroy(proc_t *proc);

/* Create thread */
thread_t *thread_create(proc_t *proc, u32 entry_point, u32 stack_size);

/* Destroy thread */
void thread_destroy(thread_t *thread);

/* Get current process */
proc_t *proc_current(void);

/* Get current thread */
thread_t *thread_current(void);

/* Process scheduling */
void proc_yield(void);
void proc_sleep(u32 ms);
void proc_wake(proc_t *proc);

/* Scheduler */
void scheduler_init(void);
void scheduler_tick(void);
void scheduler_switch(void);

/* Process operations */
int proc_fork(void);
int proc_exec(const char *path, char *const argv[]);
int proc_exit(int status);
int proc_wait(u32 pid, int *status);

/* Get process */
proc_t *proc_get(u32 pid);
proc_t *proc_find(const char *name);

/* Process ID management */
u32 proc_alloc_pid(void);
void proc_free_pid(u32 pid);

/* Thread operations */
thread_t *thread_get(u32 tid);
thread_t *thread_find(const char *name);

#endif /* PROC_H */