#include "ramdisk.h"
#include "memory.h"

/* WAD ramdisk data */
static uint8_t *wad_data = 0;
static size_t wad_size = 0;

/* File handle pool */
#define MAX_FILES 16
static FILE file_pool[MAX_FILES];

/* Fake stderr/stdout/stdin */
static FILE fake_stderr_file;
static FILE fake_stdout_file;
static FILE fake_stdin_file;
FILE *stderr = &fake_stderr_file;
FILE *stdout = &fake_stdout_file;
FILE *stdin  = &fake_stdin_file;

/* Simple case-insensitive substring search */
static int str_contains_wad(const char *s) {
    /* Check if string contains "doom1.wad" case-insensitively */
    for (int i = 0; s[i]; i++) {
        const char *target = "doom1.wad";
        int j = 0;
        int k = i;
        while (target[j]) {
            char c = s[k];
            char t = target[j];
            /* Lowercase */
            if (c >= 'A' && c <= 'Z') c += 32;
            if (t >= 'A' && t <= 'Z') t += 32;
            if (c != t) break;
            j++;
            k++;
        }
        if (target[j] == 0) return 1;
    }
    return 0;
}

void ramdisk_init(multiboot_info_t *mbi) {
    if (mbi->mods_count > 0) {
        multiboot_module_t *mod = (multiboot_module_t *)mbi->mods_addr;
        wad_data = (uint8_t *)mod->mod_start;
        wad_size = mod->mod_end - mod->mod_start;
    }
    for (int i = 0; i < MAX_FILES; i++) {
        file_pool[i].in_use = 0;
    }
}

FILE *fopen(const char *path, const char *mode) {
    (void)mode;
    if (!str_contains_wad(path) || !wad_data) return (FILE *)0;

    for (int i = 0; i < MAX_FILES; i++) {
        if (!file_pool[i].in_use) {
            file_pool[i].data = wad_data;
            file_pool[i].size = wad_size;
            file_pool[i].cursor = 0;
            file_pool[i].in_use = 1;
            return &file_pool[i];
        }
    }
    return (FILE *)0;
}

int fclose(FILE *f) {
    if (f && f->in_use) f->in_use = 0;
    return 0;
}

size_t fread(void *buf, size_t size, size_t count, FILE *f) {
    if (!f || !f->in_use) return 0;
    size_t total = size * count;
    size_t remaining = f->size - f->cursor;
    if (total > remaining) total = remaining;

    uint8_t *src = f->data + f->cursor;
    uint8_t *dst = (uint8_t *)buf;
    for (size_t i = 0; i < total; i++) dst[i] = src[i];

    f->cursor += total;
    return total / size;
}

size_t fwrite(const void *buf, size_t size, size_t count, FILE *f) {
    (void)buf; (void)size; (void)count; (void)f;
    return count; /* No-op but pretend success */
}

int fseek(FILE *f, long offset, int whence) {
    if (!f || !f->in_use) return -1;
    long new_pos;
    switch (whence) {
        case SEEK_SET: new_pos = offset; break;
        case SEEK_CUR: new_pos = (long)f->cursor + offset; break;
        case SEEK_END: new_pos = (long)f->size + offset; break;
        default: return -1;
    }
    if (new_pos < 0) new_pos = 0;
    if ((size_t)new_pos > f->size) new_pos = (long)f->size;
    f->cursor = (size_t)new_pos;
    return 0;
}

long ftell(FILE *f) {
    if (!f || !f->in_use) return -1;
    return (long)f->cursor;
}

int feof(FILE *f) {
    if (!f || !f->in_use) return 1;
    return f->cursor >= f->size;
}

int fgetc(FILE *f) {
    if (!f || !f->in_use || f->cursor >= f->size) return EOF;
    return f->data[f->cursor++];
}

int ungetc(int c, FILE *f) {
    if (!f || !f->in_use || f->cursor == 0) return EOF;
    f->cursor--;
    f->data[f->cursor] = (uint8_t)c;
    return c;
}

int fflush(FILE *f) { (void)f; return 0; }
int ferror(FILE *f) { (void)f; return 0; }

char *fgets(char *s, int size, FILE *f) {
    if (!f || !f->in_use || size <= 0) return (char *)0;
    int i = 0;
    while (i < size - 1 && f->cursor < f->size) {
        s[i] = (char)f->data[f->cursor++];
        if (s[i] == '\n') { i++; break; }
        i++;
    }
    if (i == 0) return (char *)0;
    s[i] = '\0';
    return s;
}

int fputs(const char *s, FILE *f) { (void)s; (void)f; return 0; }
int fputc(int c, FILE *f) { (void)c; (void)f; return c; }

/* Serial output for debug */
static void _ser_putc(char c) {
    uint8_t st;
    do { __asm__ volatile("inb %1, %0" : "=a"(st) : "Nd"((uint16_t)0x3FD)); } while (!(st & 0x20));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)c), "Nd"((uint16_t)0x3F8));
}
static void _ser_puts(const char *s) { while (*s) { if (*s == '\n') _ser_putc('\r'); _ser_putc(*s++); } }

int fprintf(FILE *f, const char *fmt, ...) {
    (void)f;
    char buf[256];
    __builtin_va_list args;
    __builtin_va_start(args, fmt);
    extern int vsnprintf(char *, size_t, const char *, __builtin_va_list);
    vsnprintf(buf, sizeof(buf), fmt, args);
    __builtin_va_end(args);
    _ser_puts(buf);
    return 0;
}
int printf(const char *fmt, ...) {
    char buf[256];
    __builtin_va_list args;
    __builtin_va_start(args, fmt);
    extern int vsnprintf(char *, size_t, const char *, __builtin_va_list);
    vsnprintf(buf, sizeof(buf), fmt, args);
    __builtin_va_end(args);
    _ser_puts(buf);
    return 0;
}
int puts(const char *s) { _ser_puts(s); _ser_puts("\n"); return 0; }
int putchar(int c) { _ser_putc((char)c); return c; }

int remove(const char *path) { (void)path; return 0; }
int rename(const char *old, const char *new_name) { (void)old; (void)new_name; return 0; }
