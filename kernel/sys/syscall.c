/*
 * CyanxOS - System Call Implementation
 */

#include <syscall.h>
#include <fs.h>
#include <proc.h>
#include <timer.h>
#include <vga.h>
#include <mm.h>
#include <string.h>
#include <idt.h>
#include <gdt.h>

/* External syscall entry point */
extern void syscall_entry(void);

/* System call handler table */
static syscall_handler_t syscall_table[SYS_MAX];

/* Initialize system calls */
void syscall_init(void) {
    /* Clear syscall table */
    memset(syscall_table, 0, sizeof(syscall_table));
    
    /* Register system call handlers */
    syscall_register(SYS_OPEN,      (syscall_handler_t)sys_open);
    syscall_register(SYS_CLOSE,     (syscall_handler_t)sys_close);
    syscall_register(SYS_READ,      (syscall_handler_t)sys_read);
    syscall_register(SYS_WRITE,     (syscall_handler_t)sys_write);
    syscall_register(SYS_SEEK,      (syscall_handler_t)sys_seek);
    syscall_register(SYS_PUTS,      (syscall_handler_t)sys_puts);
    syscall_register(SYS_GETPID,    (syscall_handler_t)sys_getpid);
    syscall_register(SYS_EXIT,      (syscall_handler_t)sys_exit);
    syscall_register(SYS_FORK,      (syscall_handler_t)sys_fork);
    syscall_register(SYS_EXEC,      (syscall_handler_t)sys_exec);
    syscall_register(SYS_SLEEP,     (syscall_handler_t)sys_sleep);
    syscall_register(SYS_TIME,       (syscall_handler_t)sys_time);
    
    /* Setup syscall interrupt (INT 0x80) */
    idt_set_gate(0x80, (u32)syscall_entry, GDT_KERNEL_CODE,
                 IDT_FLAG_PRESENT | IDT_FLAG_RING3 | IDT_TYPE_TRAP);
}

/* Register system call handler */
void syscall_register(syscall_num_t num, syscall_handler_t handler) {
    if (num < SYS_MAX) {
        syscall_table[num] = handler;
    }
}

/* System call dispatcher */
long syscall_dispatch(syscall_num_t num, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5) {
    if (num >= SYS_MAX || syscall_table[num] == NULL) {
        return -1;  /* Invalid syscall */
    }
    
    return syscall_table[num](arg1, arg2, arg3, arg4, arg5);
}

/* sys_open - Open a file */
long sys_open(const char *path, u32 flags, u32 mode) {
    (void)mode;  /* Unused parameter */
    
    file_t *file = fs_open(path, flags);
    if (file == NULL) {
        return -1;
    }
    
    /* Assign file descriptor */
    proc_t *proc = proc_current();
    if (proc == NULL) {
        return -1;
    }
    
    int fd = -1;
    for (int i = 0; i < PROC_MAX_OPEN; i++) {
        if (proc->file_desc[i].file == NULL) {
            fd = i;
            proc->file_desc[i].file = file;
            proc->file_desc[i].flags = flags;
            proc->file_desc[i].offset = 0;
            break;
        }
    }
    
    return fd;
}

/* sys_close - Close a file */
long sys_close(int fd) {
    proc_t *proc = proc_current();
    if (proc == NULL || fd < 0 || fd >= PROC_MAX_OPEN) {
        return -1;
    }
    
    file_t *file = proc->file_desc[fd].file;
    if (file == NULL) {
        return -1;
    }
    
    fs_close(file);
    proc->file_desc[fd].file = NULL;
    
    return 0;
}

/* sys_read - Read from a file */
long sys_read(int fd, void *buf, size_t count) {
    proc_t *proc = proc_current();
    if (proc == NULL || fd < 0 || fd >= PROC_MAX_OPEN) {
        return -1;
    }
    
    file_t *file = proc->file_desc[fd].file;
    if (file == NULL) {
        return -1;
    }
    
    return fs_read(file, buf, count);
}

/* sys_write - Write to a file */
long sys_write(int fd, const void *buf, size_t count) {
    proc_t *proc = proc_current();
    if (proc == NULL || fd < 0 || fd >= PROC_MAX_OPEN) {
        return -1;
    }
    
    file_t *file = proc->file_desc[fd].file;
    if (file == NULL) {
        return -1;
    }
    
    return fs_write(file, buf, count);
}

/* sys_seek - Seek in a file */
long sys_seek(int fd, long offset, int whence) {
    proc_t *proc = proc_current();
    if (proc == NULL || fd < 0 || fd >= PROC_MAX_OPEN) {
        return -1;
    }
    
    file_t *file = proc->file_desc[fd].file;
    if (file == NULL) {
        return -1;
    }
    
    return fs_seek(file, offset, whence);
}

/* sys_puts - Print string to terminal */
long sys_puts(const char *str) {
    vga_puts(str);
    return strlen(str);
}

/* sys_getpid - Get process ID */
long sys_getpid(void) {
    proc_t *proc = proc_current();
    return proc != NULL ? (long)proc->pid : -1L;
}

/* sys_exit - Exit process */
long sys_exit(int status) {
    (void)status;  /* Unused parameter */
    
    proc_t *proc = proc_current();
    if (proc == NULL) {
        return -1;
    }
    
    proc->state = PROC_STATE_ZOMBIE;
    
    /* Schedule next process */
    scheduler_switch();
    
    return 0;  /* Never reached */
}

/* sys_fork - Fork process */
long sys_fork(void) {
    proc_t *parent = proc_current();
    if (parent == NULL) {
        return -1;
    }
    
    proc_t *child = proc_create(parent->name, parent->main_thread->eip);
    if (child == NULL) {
        return -1;
    }
    
    child->parent_pid = parent->pid;
    
    /* Copy file descriptors */
    for (int i = 0; i < PROC_MAX_OPEN; i++) {
        if (parent->file_desc[i].file != NULL) {
            child->file_desc[i] = parent->file_desc[i];
            child->file_desc[i].file->ref_count++;
        }
    }
    
    return child->pid;
}

/* sys_exec - Execute program */
long sys_exec(const char *path) {
    (void)path;  /* Unused parameter */
    
    /* For now, this is a placeholder */
    /* A proper implementation would load a binary from filesystem */
    return -1;
}

/* sys_sleep - Sleep for specified time */
long sys_sleep(u32 seconds) {
    timer_sleep(seconds * 1000);  /* Convert to milliseconds */
    return 0;
}

/* sys_time - Get current time */
long sys_time(void) {
    return timer_get_time_sec();
}