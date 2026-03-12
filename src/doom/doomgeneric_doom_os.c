#include "doomgeneric.h"
#include "doomkeys.h"
#include "../keyboard.h"
#include "../timer.h"
#include "../framebuffer.h"

void DG_Init(void) {
    /* Hardware already initialized by kernel_main */
}

/* serial debug helper */
static void _serial_putc(char c) {
    uint8_t status;
    do { __asm__ volatile("inb %1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FD)); } while (!(status & 0x20));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)c), "Nd"((uint16_t)0x3F8));
}
static void _serial_puts(const char *s) { while (*s) { if (*s == '\n') _serial_putc('\r'); _serial_putc(*s++); } }

static int frame_count = 0;

void DG_DrawFrame(void) {
    frame_count++;
    if (frame_count <= 3 || (frame_count % 100) == 0) {
        _serial_puts("DG_DrawFrame #");
        char buf[16];
        int n = frame_count, i = 0;
        if (n == 0) buf[i++] = '0';
        else { char tmp[16]; int j = 0; while (n > 0) { tmp[j++] = '0' + n % 10; n /= 10; } while (j > 0) buf[i++] = tmp[--j]; }
        buf[i] = 0;
        _serial_puts(buf);
        _serial_puts("\n");
    }
    fb_blit(DG_ScreenBuffer, DOOMGENERIC_RESX, DOOMGENERIC_RESY);
}

void DG_SleepMs(uint32_t ms) {
    timer_sleep_ms(ms);
}

uint32_t DG_GetTicksMs(void) {
    return timer_get_ticks();
}

int DG_GetKey(int *pressed, unsigned char *doomKey) {
    key_event_t event;
    if (keyboard_get_event(&event)) {
        *pressed = event.pressed;
        *doomKey = event.key;
        return 1;
    }
    return 0;
}

void DG_SetWindowTitle(const char *title) {
    (void)title;
}
