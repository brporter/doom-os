#include "memory.h"
#include <stdint.h>

/* 8 MB heap arena (conservative to fit in 32MB with kernel+WAD+framebuffer) */
#define HEAP_SIZE (8 * 1024 * 1024)

static uint8_t heap[HEAP_SIZE] __attribute__((aligned(16)));
static size_t heap_offset = 0;

void memory_init(void) {
    heap_offset = 0;
}

void *malloc(size_t size) {
    if (size == 0) return (void *)0;

    /* Align to 16 bytes, plus 16-byte header to store allocation size */
    size_t alloc_size = (size + 15) & ~15;
    size_t total = alloc_size + 16; /* 16-byte header for size */

    if (heap_offset + total > HEAP_SIZE) {
        return (void *)0; /* Out of memory */
    }

    /* Store size in header, return pointer after header */
    size_t *header = (size_t *)&heap[heap_offset];
    header[0] = alloc_size;
    heap_offset += total;
    return (void *)(header + 4); /* skip 16 bytes (4 * sizeof(size_t) on 32-bit) */
}

void free(void *ptr) {
    (void)ptr; /* No-op — bump allocator */
}

void *calloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;
    void *ptr = malloc(total);
    if (ptr) {
        uint8_t *p = (uint8_t *)ptr;
        for (size_t i = 0; i < total; i++) p[i] = 0;
    }
    return ptr;
}

void *realloc(void *ptr, size_t size) {
    void *new_ptr = malloc(size);
    if (new_ptr && ptr) {
        /* Retrieve old size from header */
        size_t *header = (size_t *)ptr - 4;
        size_t old_size = header[0];
        size_t copy_size = old_size < size ? old_size : size;
        uint8_t *s = (uint8_t *)ptr;
        uint8_t *d = (uint8_t *)new_ptr;
        for (size_t i = 0; i < copy_size; i++) d[i] = s[i];
    }
    return new_ptr;
}
