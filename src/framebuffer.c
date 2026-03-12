#include "framebuffer.h"

uint32_t *fb_address = 0;
uint32_t fb_pitch = 0;
uint32_t fb_width = 0;
uint32_t fb_height = 0;
uint8_t  fb_bpp = 0;

void fb_init(multiboot_info_t *mbi) {
    /* Check framebuffer info flag (bit 12) */
    if (!(mbi->flags & (1 << 12))) {
        /* No framebuffer info — hang */
        while (1) __asm__ volatile("hlt");
    }

    fb_address = (uint32_t *)(uint32_t)mbi->framebuffer_addr;
    fb_pitch   = mbi->framebuffer_pitch;
    fb_width   = mbi->framebuffer_width;
    fb_height  = mbi->framebuffer_height;
    fb_bpp     = mbi->framebuffer_bpp;
}

void fb_blit(uint32_t *src, int src_width, int src_height) {
    /* Center vertically: offset = (fb_height - src_height) / 2 */
    int y_offset = (fb_height - src_height) / 2;
    int x_offset = (fb_width - src_width) / 2;

    /* Pitch is in bytes, we work with uint32_t pointers */
    uint32_t pitch_pixels = fb_pitch / 4;

    /* Clear top bar */
    for (int y = 0; y < y_offset; y++) {
        uint32_t *row = fb_address + y * pitch_pixels;
        for (int x = 0; x < (int)fb_width; x++) {
            row[x] = 0;
        }
    }

    /* Blit source buffer */
    for (int y = 0; y < src_height; y++) {
        uint32_t *dst_row = fb_address + (y + y_offset) * pitch_pixels + x_offset;
        uint32_t *src_row = src + y * src_width;
        for (int x = 0; x < src_width; x++) {
            dst_row[x] = src_row[x];
        }
    }

    /* Clear bottom bar */
    for (int y = y_offset + src_height; y < (int)fb_height; y++) {
        uint32_t *row = fb_address + y * pitch_pixels;
        for (int x = 0; x < (int)fb_width; x++) {
            row[x] = 0;
        }
    }
}
