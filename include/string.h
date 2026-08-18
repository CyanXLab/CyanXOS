/*
 * CyanxOS - String Library
 * Production-grade string manipulation functions
 */

#ifndef STRING_H
#define STRING_H

#include <cyanxos.h>
#include <stdarg.h>

/* Memory functions */
void *memset(void *dest, int val, size_t count);
void *memcpy(void *dest, const void *src, size_t count);
void *memmove(void *dest, const void *src, size_t count);
int memcmp(const void *s1, const void *s2, size_t count);
void *memchr(const void *s, int c, size_t n);

/* String functions */
size_t strlen(const char *str);
size_t strnlen(const char *str, size_t maxlen);
char *strcpy(char *dest, const char *src);
char *strncpy(char *dest, const char *src, size_t n);
char *strcat(char *dest, const char *src);
char *strncat(char *dest, const char *src, size_t n);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strstr(const char *haystack, const char *needle);
char *strtok(char *str, const char *delim);

/* Conversion functions */
int atoi(const char *str);
long atol(const char *str);
char *itoa(int value, char *str, int base);
char *ltoa(long value, char *str, int base);
char *utoa(unsigned int value, char *str, int base);
char *ultoa(unsigned long value, char *str, int base);
char *num_to_string(unsigned long value, char *buffer, int base, bool is_signed);

/* Formatted printing */
int snprintf(char *buffer, size_t size, const char *format, ...);
int sprintf(char *buffer, const char *format, ...);

/* Case conversion */
char toupper(char c);
char tolower(char c);
int isupper(int c);
int islower(int c);
int isalpha(int c);
int isdigit(int c);
int isalnum(int c);
int isspace(int c);
int isprint(int c);

#endif /* STRING_H */