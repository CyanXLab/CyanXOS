/*
 * CyanxOS - System Call Interface Header
 */

#ifndef SYSCALL_H
#define SYSCALL_H

#include <cyanxos.h>

/* System call numbers */
typedef enum {
    /* File operations */
    SYS_OPEN       = 0,
    SYS_CLOSE      = 1,
    SYS_READ       = 2,
    SYS_WRITE      = 3,
    SYS_SEEK       = 4,
    SYS_STAT       = 5,
    SYS_FSTAT      = 6,
    SYS_IOCTL      = 7,
    
    /* Directory operations */
    SYS_MKDIR      = 8,
    SYS_RMDIR      = 9,
    SYS_CHDIR      = 10,
    SYS_GETCWD     = 11,
    SYS_READDIR    = 12,
    
    /* Process operations */
    SYS_EXEC       = 13,
    SYS_EXIT       = 14,
    SYS_FORK       = 15,
    SYS_GETPID     = 16,
    SYS_GETPPID    = 17,
    SYS_WAIT       = 18,
    SYS_KILL       = 19,
    
    /* Thread operations */
    SYS_THREAD_CREATE = 20,
    SYS_THREAD_EXIT   = 21,
    SYS_THREAD_JOIN   = 22,
    
    /* Memory operations */
    SYS_MMAP       = 23,
    SYS_MUNMAP     = 24,
    SYS_BRK        = 25,
    
    /* I/O operations */
    SYS_PUTS       = 26,
    SYS_GETS       = 27,
    SYS_PRINTF     = 28,
    
    /* GUI operations */
    SYS_GUI_INIT   = 29,
    SYS_GUI_DRAW   = 30,
    SYS_GUI_EVENT  = 31,
    
    /* Time operations */
    SYS_TIME       = 32,
    SYS_SLEEP      = 33,
    
    /* System operations */
    SYS_REBOOT     = 34,
    SYS_SHUTDOWN   = 35,
    SYS_INFO       = 36,
    
    /* Disk operations */
    SYS_DISK_READ  = 37,
    SYS_DISK_WRITE = 38,
    SYS_DISK_STAT  = 39,
    
    /* Mouse operations */
    SYS_MOUSE_POS  = 40,
    SYS_MOUSE_BTN  = 41,
    
    /* Assembler operations */
    SYS_ASSEMBLE   = 42,
    
    SYS_MAX        = 43
} syscall_num_t;

/* System call handler type */
typedef long (*syscall_handler_t)(u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);

/* Initialize system calls */
void syscall_init(void);

/* Register system call handler */
void syscall_register(syscall_num_t num, syscall_handler_t handler);

/* System call dispatcher */
long syscall_dispatch(syscall_num_t num, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);

#ifdef __KERNEL__
/* Kernel internal declarations */
long sys_open(const char *path, u32 flags, u32 mode);
long sys_close(int fd);
long sys_read(int fd, void *buf, size_t count);
long sys_write(int fd, const void *buf, size_t count);
long sys_seek(int fd, long offset, int whence);
long sys_puts(const char *str);
long sys_getpid(void);
long sys_exit(int status);
long sys_fork(void);
long sys_exec(const char *path);
long sys_sleep(u32 seconds);
long sys_time(void);
#else
/* User space declarations */
long sys_open(const char *path, u32 flags, u32 mode);
long sys_close(int fd);
long sys_read(int fd, void *buf, size_t count);
long sys_write(int fd, const void *buf, size_t count);
long sys_seek(int fd, long offset, int whence);
long sys_puts(const char *str);
long sys_getpid(void);
long sys_exit(int status);
long sys_fork(void);
long sys_exec(const char *path);
long sys_sleep(u32 ms);
long sys_time(void);
#endif

#endif /* SYSCALL_H */