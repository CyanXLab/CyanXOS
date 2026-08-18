/*
 * CyanxOS - Variable Arguments
 * Replacement for stdarg.h in freestanding environment
 */

#ifndef _STDARG_H
#define _STDARG_H

/* Variable argument list type */
typedef __builtin_va_list va_list;

/* Initialize va_list */
#define va_start(ap, last) __builtin_va_start(ap, last)

/* Get next argument */
#define va_arg(ap, type) __builtin_va_arg(ap, type)

/* Clean up va_list */
#define va_end(ap) __builtin_va_end(ap)

/* Copy va_list */
#define va_copy(dest, src) __builtin_va_copy(dest, src)

#endif /* _STDARG_H */