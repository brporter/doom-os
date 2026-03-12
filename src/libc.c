#include "libc.h"
#include "memory.h"

int errno = 0;

/* ---- Memory ---- */

void *memcpy(void *dest, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dest;
}

void *memset(void *s, int c, size_t n) {
    uint8_t *p = (uint8_t *)s;
    for (size_t i = 0; i < n; i++) p[i] = (uint8_t)c;
    return s;
}

void *memmove(void *dest, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    if (d < s) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else {
        for (size_t i = n; i > 0; i--) d[i-1] = s[i-1];
    }
    return dest;
}

int memcmp(const void *s1, const void *s2, size_t n) {
    const uint8_t *a = (const uint8_t *)s1;
    const uint8_t *b = (const uint8_t *)s2;
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) return a[i] - b[i];
    }
    return 0;
}

/* ---- Strings ---- */

size_t strlen(const char *s) {
    size_t len = 0;
    while (s[len]) len++;
    return len;
}

char *strcpy(char *dest, const char *src) {
    char *d = dest;
    while ((*d++ = *src++));
    return dest;
}

char *strncpy(char *dest, const char *src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i]; i++) dest[i] = src[i];
    for (; i < n; i++) dest[i] = '\0';
    return dest;
}

int strcmp(const char *s1, const char *s2) {
    while (*s1 && *s1 == *s2) { s1++; s2++; }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

int strncmp(const char *s1, const char *s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (s1[i] != s2[i]) return (unsigned char)s1[i] - (unsigned char)s2[i];
        if (s1[i] == '\0') return 0;
    }
    return 0;
}

int strcasecmp(const char *s1, const char *s2) {
    while (*s1 && tolower(*s1) == tolower(*s2)) { s1++; s2++; }
    return tolower(*(unsigned char *)s1) - tolower(*(unsigned char *)s2);
}

int strncasecmp(const char *s1, const char *s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int c1 = tolower((unsigned char)s1[i]);
        int c2 = tolower((unsigned char)s2[i]);
        if (c1 != c2) return c1 - c2;
        if (s1[i] == '\0') return 0;
    }
    return 0;
}

char *strcat(char *dest, const char *src) {
    char *d = dest + strlen(dest);
    while ((*d++ = *src++));
    return dest;
}

char *strncat(char *dest, const char *src, size_t n) {
    char *d = dest + strlen(dest);
    size_t i;
    for (i = 0; i < n && src[i]; i++) d[i] = src[i];
    d[i] = '\0';
    return dest;
}

char *strchr(const char *s, int c) {
    while (*s) {
        if (*s == (char)c) return (char *)s;
        s++;
    }
    return (c == 0) ? (char *)s : (char *)0;
}

char *strrchr(const char *s, int c) {
    const char *last = (char *)0;
    while (*s) {
        if (*s == (char)c) last = s;
        s++;
    }
    if (c == 0) return (char *)s;
    return (char *)last;
}

char *strstr(const char *haystack, const char *needle) {
    if (!*needle) return (char *)haystack;
    for (; *haystack; haystack++) {
        const char *h = haystack, *n = needle;
        while (*h && *n && *h == *n) { h++; n++; }
        if (!*n) return (char *)haystack;
    }
    return (char *)0;
}

char *strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *d = (char *)malloc(len);
    if (d) memcpy(d, s, len);
    return d;
}

/* ---- Character classification ---- */

int toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isspace(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isprint(int c) { return c >= 0x20 && c <= 0x7E; }
int isxdigit(int c) { return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int isgraph(int c) { return c > 0x20 && c <= 0x7E; }
int ispunct(int c) { return isgraph(c) && !isalnum(c); }
int iscntrl(int c) { return (c >= 0 && c < 0x20) || c == 0x7F; }

/* ---- Conversion ---- */

int atoi(const char *s) {
    return (int)strtol(s, (char **)0, 10);
}

long atol(const char *s) {
    return strtol(s, (char **)0, 10);
}

long strtol(const char *nptr, char **endptr, int base) {
    const char *s = nptr;
    long result = 0;
    int neg = 0;

    while (isspace(*s)) s++;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') s++;

    if (base == 0) {
        if (*s == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
        else if (*s == '0') { base = 8; s++; }
        else base = 10;
    } else if (base == 16 && *s == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }

    while (*s) {
        int digit;
        if (*s >= '0' && *s <= '9') digit = *s - '0';
        else if (*s >= 'a' && *s <= 'z') digit = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'Z') digit = *s - 'A' + 10;
        else break;
        if (digit >= base) break;
        result = result * base + digit;
        s++;
    }

    if (endptr) *endptr = (char *)s;
    return neg ? -result : result;
}

unsigned long strtoul(const char *nptr, char **endptr, int base) {
    return (unsigned long)strtol(nptr, endptr, base);
}

/* ---- Formatting ---- */

static void put_char(char *buf, size_t size, size_t *pos, char c) {
    if (*pos < size - 1) buf[*pos] = c;
    (*pos)++;
}

static void put_string(char *buf, size_t size, size_t *pos, const char *s) {
    while (*s) put_char(buf, size, pos, *s++);
}

static void put_int(char *buf, size_t size, size_t *pos,
                    long val, int base, int is_signed, int width,
                    char pad, int uppercase) {
    char tmp[32];
    int i = 0;
    int neg = 0;
    unsigned long uval;

    if (is_signed && val < 0) { neg = 1; uval = (unsigned long)(-val); }
    else uval = (unsigned long)val;

    if (uval == 0) tmp[i++] = '0';
    else {
        while (uval > 0) {
            int d = uval % base;
            tmp[i++] = d < 10 ? '0' + d : (uppercase ? 'A' : 'a') + d - 10;
            uval /= base;
        }
    }
    if (neg) tmp[i++] = '-';

    /* Pad */
    while (i < width) tmp[i++] = pad;

    /* Output reversed */
    for (int j = i - 1; j >= 0; j--) put_char(buf, size, pos, tmp[j]);
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args) {
    size_t pos = 0;

    if (size == 0) return 0;

    while (*fmt) {
        if (*fmt != '%') {
            put_char(buf, size, &pos, *fmt++);
            continue;
        }
        fmt++; /* skip '%' */

        /* Flags */
        char pad = ' ';
        int left_align = 0;
        if (*fmt == '-') { left_align = 1; fmt++; }
        if (*fmt == '0') { pad = '0'; fmt++; }

        /* Width */
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }

        /* Precision */
        int has_precision = 0;
        int precision = 0;
        if (*fmt == '.') {
            has_precision = 1;
            fmt++;
            while (*fmt >= '0' && *fmt <= '9') {
                precision = precision * 10 + (*fmt - '0');
                fmt++;
            }
        }

        /* Length modifier */
        int is_long = 0;
        if (*fmt == 'l') { is_long = 1; fmt++; }

        /* Specifier */
        switch (*fmt) {
            case 'd': case 'i': {
                long val = is_long ? va_arg(args, long) : (long)va_arg(args, int);
                int int_width = has_precision ? precision : width;
                char int_pad = has_precision ? '0' : pad;
                if (!left_align) {
                    put_int(buf, size, &pos, val, 10, 1, int_width, int_pad, 0);
                } else {
                    size_t start = pos;
                    put_int(buf, size, &pos, val, 10, 1, has_precision ? precision : 0, has_precision ? '0' : ' ', 0);
                    int len = (int)(pos - start);
                    while (len < width) { put_char(buf, size, &pos, ' '); len++; }
                }
                break;
            }
            case 'u': {
                unsigned long val = is_long ? va_arg(args, unsigned long) : (unsigned long)va_arg(args, unsigned int);
                int int_width = has_precision ? precision : width;
                char int_pad = has_precision ? '0' : pad;
                put_int(buf, size, &pos, (long)val, 10, 0, int_width, int_pad, 0);
                break;
            }
            case 'x': {
                unsigned long val = is_long ? va_arg(args, unsigned long) : (unsigned long)va_arg(args, unsigned int);
                int int_width = has_precision ? precision : width;
                char int_pad = has_precision ? '0' : pad;
                put_int(buf, size, &pos, (long)val, 16, 0, int_width, int_pad, 0);
                break;
            }
            case 'X': {
                unsigned long val = is_long ? va_arg(args, unsigned long) : (unsigned long)va_arg(args, unsigned int);
                int int_width = has_precision ? precision : width;
                char int_pad = has_precision ? '0' : pad;
                put_int(buf, size, &pos, (long)val, 16, 0, int_width, int_pad, 1);
                break;
            }
            case 'c': {
                char c = (char)va_arg(args, int);
                put_char(buf, size, &pos, c);
                break;
            }
            case 's': {
                const char *s = va_arg(args, const char *);
                if (!s) s = "(null)";
                int slen = (int)strlen(s);
                if (has_precision && precision < slen) slen = precision;
                if (!left_align) {
                    int plen = slen;
                    while (plen < width) { put_char(buf, size, &pos, ' '); plen++; }
                    for (int si = 0; si < slen; si++) put_char(buf, size, &pos, s[si]);
                } else {
                    for (int si = 0; si < slen; si++) put_char(buf, size, &pos, s[si]);
                    int plen = slen;
                    while (plen < width) { put_char(buf, size, &pos, ' '); plen++; }
                }
                break;
            }
            case 'p': {
                unsigned long val = (unsigned long)va_arg(args, void *);
                put_string(buf, size, &pos, "0x");
                put_int(buf, size, &pos, (long)val, 16, 0, 8, '0', 0);
                break;
            }
            case '%':
                put_char(buf, size, &pos, '%');
                break;
            default:
                put_char(buf, size, &pos, '%');
                put_char(buf, size, &pos, *fmt);
                break;
        }
        fmt++;
    }

    buf[pos < size ? pos : size - 1] = '\0';
    return (int)pos;
}

int snprintf(char *buf, size_t size, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, size, fmt, args);
    va_end(args);
    return ret;
}

int sprintf(char *buf, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, 0x7FFFFFFF, fmt, args);
    va_end(args);
    return ret;
}

int sscanf(const char *str, const char *fmt, ...) {
    /* Minimal sscanf: supports %d, %s, %x */
    va_list args;
    va_start(args, fmt);
    int count = 0;

    while (*fmt && *str) {
        if (*fmt == '%') {
            fmt++;
            if (*fmt == 'd' || *fmt == 'i') {
                int *p = va_arg(args, int *);
                *p = (int)strtol(str, (char **)&str, 10);
                count++;
                fmt++;
            } else if (*fmt == 'x') {
                unsigned int *p = va_arg(args, unsigned int *);
                *p = (unsigned int)strtoul(str, (char **)&str, 16);
                count++;
                fmt++;
            } else if (*fmt == 's') {
                char *p = va_arg(args, char *);
                while (*str && !isspace(*str)) *p++ = *str++;
                *p = '\0';
                count++;
                fmt++;
            } else {
                break;
            }
        } else if (isspace(*fmt)) {
            while (isspace(*str)) str++;
            fmt++;
        } else {
            if (*str != *fmt) break;
            str++;
            fmt++;
        }
    }

    va_end(args);
    return count;
}

/* ---- Other ---- */

void exit(int status) {
    (void)status;
    __asm__ volatile("cli");
    while (1) __asm__ volatile("hlt");
}

void abort(void) {
    exit(1);
}

int abs(int x) {
    return x < 0 ? -x : x;
}

static unsigned int rand_seed = 1;

int rand(void) {
    rand_seed = rand_seed * 1103515245 + 12345;
    return (rand_seed >> 16) & 0x7FFF;
}

void srand(unsigned int seed) {
    rand_seed = seed;
}

void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *)) {
    /* Simple insertion sort — good enough for DOOM's small sorts */
    uint8_t *arr = (uint8_t *)base;
    uint8_t tmp[256]; /* Max element size */
    for (size_t i = 1; i < nmemb; i++) {
        memcpy(tmp, arr + i * size, size);
        size_t j = i;
        while (j > 0 && compar(arr + (j - 1) * size, tmp) > 0) {
            memcpy(arr + j * size, arr + (j - 1) * size, size);
            j--;
        }
        memcpy(arr + j * size, tmp, size);
    }
}

char *getenv(const char *name) {
    (void)name;
    return (char *)0;
}

time_t time(time_t *t) {
    if (t) *t = 0;
    return 0;
}

struct tm *localtime(const time_t *timer) {
    (void)timer;
    static struct tm tm = {0};
    return &tm;
}

sighandler_t signal(int signum, sighandler_t handler) {
    (void)signum;
    (void)handler;
    return (sighandler_t)0;
}

/* ---- Additional stubs needed by doomgeneric ---- */

/* Serial putc for debug */
static void _libc_ser_putc(char c) {
    uint8_t st;
    do { __asm__ volatile("inb %1, %0" : "=a"(st) : "Nd"((uint16_t)0x3FD)); } while (!(st & 0x20));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)c), "Nd"((uint16_t)0x3F8));
}
static void _libc_ser_puts(const char *s) { while (*s) { if (*s == '\n') _libc_ser_putc('\r'); _libc_ser_putc(*s++); } }

/* vfprintf — used by I_Error */
int vfprintf(void *f, const char *fmt, va_list args) {
    (void)f;
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, args);
    _libc_ser_puts(buf);
    return 0;
}

/* system() stub */
int system(const char *cmd) {
    (void)cmd;
    return -1;
}

/* atof stub — DOOM uses this for config parsing */
double atof(const char *s) {
    (void)s;
    return 0.0;
}

/* fabs stub */
double fabs(double x) {
    return x < 0 ? -x : x;
}

/* GCC stack protector stub */
void __stack_chk_fail(void) {
    while (1) __asm__ volatile("cli; hlt");
}

/* 64-bit division helpers for i386 (normally provided by libgcc) */
typedef long long int64_t_ll;
typedef unsigned long long uint64_t_ll;

uint64_t_ll __udivdi3(uint64_t_ll num, uint64_t_ll den) {
    uint64_t_ll quot = 0, qbit = 1;
    if (den == 0) while (1); /* Division by zero */
    while ((int64_t_ll)den >= 0) { den <<= 1; qbit <<= 1; }
    while (qbit) {
        if (den <= num) { num -= den; quot += qbit; }
        den >>= 1; qbit >>= 1;
    }
    return quot;
}

int64_t_ll __divdi3(int64_t_ll num, int64_t_ll den) {
    int neg = 0;
    if (num < 0) { num = -num; neg = !neg; }
    if (den < 0) { den = -den; neg = !neg; }
    uint64_t_ll result = __udivdi3((uint64_t_ll)num, (uint64_t_ll)den);
    return neg ? -(int64_t_ll)result : (int64_t_ll)result;
}

uint64_t_ll __umoddi3(uint64_t_ll num, uint64_t_ll den) {
    return num - __udivdi3(num, den) * den;
}

int64_t_ll __moddi3(int64_t_ll num, int64_t_ll den) {
    int neg = 0;
    if (num < 0) { num = -num; neg = 1; }
    if (den < 0) den = -den;
    uint64_t_ll result = __umoddi3((uint64_t_ll)num, (uint64_t_ll)den);
    return neg ? -(int64_t_ll)result : (int64_t_ll)result;
}
