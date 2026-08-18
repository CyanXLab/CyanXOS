/*
 * CyanxOS - Standard Boolean
 * Replacement for stdbool.h in freestanding environment
 */

#ifndef _STDBOOL_H
#define _STDBOOL_H

/* Boolean type */
typedef int bool;

/* Boolean constants */
#define true 1
#define false 0

#define __bool_true_false_are_defined 1

#endif /* _STDBOOL_H */