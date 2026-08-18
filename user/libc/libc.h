/*
 * CyanxOS - User Space C Library Header
 */

#ifndef LIBC_H
#define LIBC_H

#include <cyanxos.h>
#include <stdarg.h>

/* System call wrapper */
static inline long syscall0(long num) {
    long ret;
    __asm__ __volatile__ (
        "int $0x80"
        : "=a"(ret)
        : "a"(num)
    );
    return ret;
}

static inline long syscall1(long num, long arg1) {
    long ret;
    __asm__ __volatile__ (
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(arg1)
    );
    return ret;
}

static inline long syscall2(long num, long arg1, long arg2) {
    long ret;
    __asm__ __volatile__ (
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(arg1), "c"(arg2)
    );
    return ret;
}

static inline long syscall3(long num, long arg1, long arg2, long arg3) {
    long ret;
    __asm__ __volatile__ (
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(arg1), "c"(arg2), "d"(arg3)
    );
    return ret;
}

/* File operations */
int open(const char *path, int flags);
int close(int fd);
int read(int fd, void *buf, size_t count);
int write(int fd, const void *buf, size_t count);
int seek(int fd, long offset, int whence);

/* Terminal operations */
int puts(const char *str);
int printf(const char *format, ...);
char getchar(void);

/* Process operations */
int getpid(void);
int exit(int status);
int fork(void);
int exec(const char *path);
int wait(int *status);
int kill(int pid);

/* Memory operations */
void *malloc(size_t size);
void free(void *ptr);

/* Time operations */
unsigned int time(void);
void sleep(unsigned int ms);

/* String operations */
size_t strlen(const char *str);
char *strcpy(char *dest, const char *src);
int strcmp(const char *s1, const char *s2);
char *strcat(char *dest, const char *src);

#endif /* LIBC_H */