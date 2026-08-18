/*
 * CyanxOS - User Space C Library Implementation
 */

#include "libc.h"
#include <string.h>
#include <syscall.h>

/* File operations */
int open(const char *path, int flags) {
    return (int)syscall2(SYS_OPEN, (long)path, (long)flags);
}

int close(int fd) {
    return (int)syscall1(SYS_CLOSE, (long)fd);
}

int read(int fd, void *buf, size_t count) {
    return (int)syscall3(SYS_READ, (long)fd, (long)buf, (long)count);
}

int write(int fd, const void *buf, size_t count) {
    return (int)syscall3(SYS_WRITE, (long)fd, (long)buf, (long)count);
}

int seek(int fd, long offset, int whence) {
    return (int)syscall3(SYS_SEEK, (long)fd, (long)offset, (long)whence);
}

/* Terminal operations */
int puts(const char *str) {
    return (int)syscall1(SYS_PUTS, (long)str);
}

/* Printf implementation */
static void print_num(long value, int base, int is_signed) {
    char buffer[32];
    num_to_string(value, buffer, base, is_signed);
    puts(buffer);
}

int printf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    int count = 0;
    char buffer[256];
    int pos = 0;
    
    while (*format && pos < 255) {
        if (*format == '%') {
            format++;
            switch (*format) {
            case 'd':
            case 'i':
                print_num(va_arg(args, int), 10, true);
                count++;
                break;
            case 'u':
                print_num(va_arg(args, unsigned int), 10, false);
                count++;
                break;
            case 'x':
                print_num(va_arg(args, unsigned int), 16, false);
                count++;
                break;
            case 's':
                puts(va_arg(args, const char *));
                count++;
                break;
            case 'c':
                buffer[pos++] = (char)va_arg(args, int);
                count++;
                break;
            case '%':
                buffer[pos++] = '%';
                count++;
                break;
            default:
                buffer[pos++] = '%';
                buffer[pos++] = *format;
                count += 2;
                break;
            }
        } else {
            buffer[pos++] = *format;
            count++;
        }
        format++;
    }
    
    buffer[pos] = '\0';
    if (pos > 0) {
        puts(buffer);
    }
    
    va_end(args);
    return count;
}

char getchar(void) {
    return (char)syscall0(SYS_GETS);
}

/* Process operations */
int getpid(void) {
    return (int)syscall0(SYS_GETPID);
}

int exit(int status) {
    syscall1(SYS_EXIT, (long)status);
    return 0;  /* Never reached */
}

int fork(void) {
    return (int)syscall0(SYS_FORK);
}

int exec(const char *path) {
    return (int)syscall1(SYS_EXEC, (long)path);
}

int wait(int *status) {
    return (int)syscall2(SYS_WAIT, 0, (long)status);
}

int kill(int pid) {
    return (int)syscall2(SYS_KILL, (long)pid, 0);
}

/* Memory operations */
void *malloc(size_t size) {
    return (void *)syscall2(SYS_MMAP, 0, (long)size);
}

void free(void *ptr) {
    syscall2(SYS_MUNMAP, (long)ptr, 0);
}

/* Time operations */
unsigned int time(void) {
    return (unsigned int)syscall0(SYS_TIME);
}

void sleep(unsigned int ms) {
    syscall1(SYS_SLEEP, (long)ms);
}