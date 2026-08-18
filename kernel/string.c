/*
 * CyanxOS - String Library Implementation
 */

#include <string.h>

/* Set memory */
void *memset(void *dest, int val, size_t count) {
    u8 *ptr = (u8 *)dest;
    while (count--) {
        *ptr++ = (u8)val;
    }
    return dest;
}

/* Copy memory */
void *memcpy(void *dest, const void *src, size_t count) {
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;
    while (count--) {
        *d++ = *s++;
    }
    return dest;
}

/* Move memory (handles overlapping regions) */
void *memmove(void *dest, const void *src, size_t count) {
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;
    
    if (d < s) {
        while (count--) {
            *d++ = *s++;
        }
    } else {
        d += count;
        s += count;
        while (count--) {
            *--d = *--s;
        }
    }
    return dest;
}

/* Compare memory */
int memcmp(const void *s1, const void *s2, size_t count) {
    const u8 *p1 = (const u8 *)s1;
    const u8 *p2 = (const u8 *)s2;
    
    while (count--) {
        if (*p1 != *p2) {
            return *p1 - *p2;
        }
        p1++;
        p2++;
    }
    return 0;
}

/* Find character in memory */
void *memchr(const void *s, int c, size_t n) {
    const u8 *p = (const u8 *)s;
    while (n--) {
        if (*p == (u8)c) {
            return (void *)p;
        }
        p++;
    }
    return NULL;
}

/* String length */
size_t strlen(const char *str) {
    size_t len = 0;
    while (*str++) {
        len++;
    }
    return len;
}

/* String length with limit */
size_t strnlen(const char *str, size_t maxlen) {
    size_t len = 0;
    while (*str++ && len < maxlen) {
        len++;
    }
    return len;
}

/* Copy string */
char *strcpy(char *dest, const char *src) {
    char *ret = dest;
    while ((*dest++ = *src++));
    return ret;
}

/* Copy string with limit */
char *strncpy(char *dest, const char *src, size_t n) {
    char *ret = dest;
    while (n && (*dest++ = *src++)) {
        n--;
    }
    while (n--) {
        *dest++ = '\0';
    }
    return ret;
}

/* Concatenate strings */
char *strcat(char *dest, const char *src) {
    char *ret = dest;
    while (*dest) {
        dest++;
    }
    while ((*dest++ = *src++));
    return ret;
}

/* Concatenate strings with limit */
char *strncat(char *dest, const char *src, size_t n) {
    char *ret = dest;
    while (*dest) {
        dest++;
    }
    while (n && (*dest++ = *src++)) {
        n--;
    }
    *dest = '\0';
    return ret;
}

/* Compare strings */
int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const u8 *)s1 - *(const u8 *)s2;
}

/* Compare strings with limit */
int strncmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) {
        return 0;
    }
    return *(const u8 *)s1 - *(const u8 *)s2;
}

/* Find character in string */
char *strchr(const char *s, int c) {
    while (*s) {
        if (*s == (char)c) {
            return (char *)s;
        }
        s++;
    }
    if (c == '\0') {
        return (char *)s;
    }
    return NULL;
}

/* Find character in string from end */
char *strrchr(const char *s, int c) {
    const char *last = NULL;
    while (*s) {
        if (*s == (char)c) {
            last = s;
        }
        s++;
    }
    if (c == '\0') {
        return (char *)s;
    }
    return (char *)last;
}

/* Find substring */
char *strstr(const char *haystack, const char *needle) {
    size_t needle_len = strlen(needle);
    if (needle_len == 0) {
        return (char *)haystack;
    }
    
    while (*haystack) {
        if (*haystack == *needle) {
            if (strncmp(haystack, needle, needle_len) == 0) {
                return (char *)haystack;
            }
        }
        haystack++;
    }
    return NULL;
}

/* String tokenizer (not thread-safe) */
static char *strtok_last = NULL;

char *strtok(char *str, const char *delim) {
    if (str == NULL) {
        str = strtok_last;
        if (str == NULL) {
            return NULL;
        }
    }
    
    /* Skip leading delimiters */
    while (*str && strchr(delim, *str)) {
        str++;
    }
    
    if (*str == '\0') {
        strtok_last = NULL;
        return NULL;
    }
    
    char *token = str;
    
    /* Find end of token */
    while (*str && !strchr(delim, *str)) {
        str++;
    }
    
    if (*str) {
        *str++ = '\0';
        strtok_last = str;
    } else {
        strtok_last = NULL;
    }
    
    return token;
}

/* String to integer */
int atoi(const char *str) {
    int sign = 1;
    int value = 0;
    
    while (isspace(*str)) {
        str++;
    }
    
    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }
    
    while (isdigit(*str)) {
        value = value * 10 + (*str - '0');
        str++;
    }
    
    return sign * value;
}

/* String to long */
long atol(const char *str) {
    long sign = 1;
    long value = 0;
    
    while (isspace(*str)) {
        str++;
    }
    
    if (*str == '-') {
        sign = -1;
        str++;
    } else if (*str == '+') {
        str++;
    }
    
    while (isdigit(*str)) {
        value = value * 10 + (*str - '0');
        str++;
    }
    
    return sign * value;
}

/* Integer to string */
char *num_to_string(unsigned long value, char *str, int base, bool is_signed) {
    static const char digits[] = "0123456789ABCDEF";
    char buffer[65];
    char *ptr = &buffer[64];
    bool negative = false;
    long signed_value = (long)value;
    
    *ptr = '\0';
    
    if (is_signed && signed_value < 0) {
        negative = true;
        value = -signed_value;
    }
    
    if (value == 0) {
        *--ptr = '0';
    } else {
        while (value) {
            *--ptr = digits[value % base];
            value /= base;
        }
    }
    
    if (negative) {
        *--ptr = '-';
    }
    
    char *dest = str;
    while (*ptr) {
        *dest++ = *ptr++;
    }
    *dest = '\0';
    
    return str;
}

char *itoa(int value, char *str, int base) {
    return num_to_string((unsigned long)value, str, base, true);
}

char *ltoa(long value, char *str, int base) {
    return num_to_string((unsigned long)value, str, base, true);
}

char *utoa(unsigned int value, char *str, int base) {
    return num_to_string((unsigned long)value, str, base, false);
}

char *ultoa(unsigned long value, char *str, int base) {
    return num_to_string(value, str, base, false);
}

/* Character conversion */
char toupper(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 'A';
    }
    return c;
}

char tolower(char c) {
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 'a';
    }
    return c;
}

/* Character classification */
int isupper(int c) {
    return c >= 'A' && c <= 'Z';
}

int islower(int c) {
    return c >= 'a' && c <= 'z';
}

int isalpha(int c) {
    return isupper(c) || islower(c);
}

int isdigit(int c) {
    return c >= '0' && c <= '9';
}

int isalnum(int c) {
    return isalpha(c) || isdigit(c);
}

int isspace(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

int isprint(int c) {
    return c >= 0x20 && c <= 0x7E;
}

/* sprintf - simple formatted printing to buffer */
int snprintf(char *buffer, size_t size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    if (buffer == NULL || size == 0) {
        return -1;
    }
    
    size_t pos = 0;
    const char *fmt = format;
    
    while (*fmt && pos < size - 1) {
        if (*fmt == '%') {
            fmt++;
            if (*fmt == '%') {
                buffer[pos++] = '%';
                fmt++;
            } else if (*fmt == 'd' || *fmt == 'i') {
                int value = va_arg(args, int);
                char temp[32];
                itoa(value, temp, 10);
                int len = strlen(temp);
                if (pos + len < size - 1) {
                    strcpy(&buffer[pos], temp);
                    pos += len;
                }
                fmt++;
            } else if (*fmt == 'u') {
                unsigned int value = va_arg(args, unsigned int);
                char temp[32];
                utoa(value, temp, 10);
                int len = strlen(temp);
                if (pos + len < size - 1) {
                    strcpy(&buffer[pos], temp);
                    pos += len;
                }
                fmt++;
            } else if (*fmt == 'x' || *fmt == 'X') {
                int value = va_arg(args, int);
                char temp[32];
                utoa(value, temp, 16);
                int len = strlen(temp);
                if (pos + len < size - 1) {
                    strcpy(&buffer[pos], temp);
                    pos += len;
                }
                fmt++;
            } else if (*fmt == 's') {
                const char *str = va_arg(args, const char *);
                if (str == NULL) str = "(null)";
                int len = strlen(str);
                if (pos + len < size - 1) {
                    strcpy(&buffer[pos], str);
                    pos += len;
                }
                fmt++;
            } else if (*fmt == 'c') {
                char c = (char)va_arg(args, int);
                buffer[pos++] = c;
                fmt++;
            } else if (*fmt == 'l') {
                fmt++;
                if (*fmt == 'd') {
                    long value = va_arg(args, long);
                    char temp[64];
                    ltoa(value, temp, 10);
                    int len = strlen(temp);
                    if (pos + len < size - 1) {
                        strcpy(&buffer[pos], temp);
                        pos += len;
                    }
                    fmt++;
                }
            } else {
                buffer[pos++] = '%';
            }
        } else if (*fmt == '\\') {
            fmt++;
            if (*fmt == 'n') {
                buffer[pos++] = '\n';
            } else if (*fmt == 't') {
                buffer[pos++] = '\t';
            } else if (*fmt == 'r') {
                buffer[pos++] = '\r';
            } else {
                buffer[pos++] = *fmt;
            }
            fmt++;
        } else {
            buffer[pos++] = *fmt++;
        }
    }
    
    buffer[pos] = '\0';
    return pos;
}

int sprintf(char *buffer, const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    if (buffer == NULL) {
        return -1;
    }
    
    size_t pos = 0;
    const char *fmt = format;
    
    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            if (*fmt == '%') {
                buffer[pos++] = '%';
                fmt++;
            } else if (*fmt == 'd' || *fmt == 'i') {
                int value = va_arg(args, int);
                char temp[32];
                itoa(value, temp, 10);
                strcpy(&buffer[pos], temp);
                pos += strlen(temp);
                fmt++;
            } else if (*fmt == 'u') {
                unsigned int value = va_arg(args, unsigned int);
                char temp[32];
                utoa(value, temp, 10);
                strcpy(&buffer[pos], temp);
                pos += strlen(temp);
                fmt++;
            } else if (*fmt == 's') {
                const char *str = va_arg(args, const char *);
                if (str == NULL) str = "(null)";
                strcpy(&buffer[pos], str);
                pos += strlen(str);
                fmt++;
            } else {
                buffer[pos++] = '%';
            }
        } else {
            buffer[pos++] = *fmt++;
        }
    }
    
    buffer[pos] = '\0';
    return pos;
}