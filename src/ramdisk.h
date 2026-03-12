#ifndef RAMDISK_H
#define RAMDISK_H

#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

void ramdisk_init(multiboot_info_t *mbi);

/* libc-compatible file I/O shims */
typedef struct {
    uint8_t *data;
    size_t size;
    size_t cursor;
    int in_use;
} FILE;

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#define EOF (-1)

FILE *fopen(const char *path, const char *mode);
int fclose(FILE *f);
size_t fread(void *buf, size_t size, size_t count, FILE *f);
size_t fwrite(const void *buf, size_t size, size_t count, FILE *f);
int fseek(FILE *f, long offset, int whence);
long ftell(FILE *f);
int feof(FILE *f);
int fgetc(FILE *f);
int ungetc(int c, FILE *f);
int fflush(FILE *f);
int ferror(FILE *f);
char *fgets(char *s, int size, FILE *f);
int fputs(const char *s, FILE *f);
int fputc(int c, FILE *f);

/* printf/fprintf stubs */
int fprintf(FILE *f, const char *fmt, ...);
int printf(const char *fmt, ...);
int puts(const char *s);
int putchar(int c);

/* stderr stub */
extern FILE *stderr;
extern FILE *stdout;
extern FILE *stdin;

/* remove stub */
int remove(const char *path);
int rename(const char *old, const char *new_name);

#endif
