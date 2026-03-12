#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>
#include "kernel.h"

void fb_init(multiboot_info_t *mbi);
void fb_blit(uint32_t *src, int src_width, int src_height);

/* Framebuffer info — accessible by DG_DrawFrame */
extern uint32_t *fb_address;
extern uint32_t fb_pitch;
extern uint32_t fb_width;
extern uint32_t fb_height;
extern uint8_t  fb_bpp;

#endif
