/*
 * CyanxOS - Standard Definitions
 * Replacement for stddef.h in freestanding environment
 */

#ifndef _STDDEF_H
#define _STDDEF_H

#include <stdint.h>

/* NULL pointer */
#ifndef NULL
#define NULL ((void *)0)
#endif

/* Size type */
typedef uintptr_t size_t;
typedef intptr_t ssize_t;

/* Pointer difference type */
typedef intptr_t ptrdiff_t;

/* Wide character type */
typedef int wint_t;

/* Offset within a struct */
#ifndef offsetof
#define offsetof(type, member) ((size_t)&((type *)0)->member)
#endif

#endif /* _STDDEF_H */