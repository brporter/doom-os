#include "timer.h"
#include "isr.h"

static volatile uint32_t tick_count = 0;

static void timer_handler(registers_t *regs) {
    (void)regs;
    tick_count++;
}

void timer_init(void) {
    isr_register_handler(32, timer_handler);

    /* PIT channel 0, rate generator, ~1000 Hz */
    uint16_t divisor = 1193; /* 1193182 / 1000 ≈ 1193 */
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x36), "Nd"((uint16_t)0x43));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)(divisor & 0xFF)), "Nd"((uint16_t)0x40));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)(divisor >> 8)), "Nd"((uint16_t)0x40));
}

uint32_t timer_get_ticks(void) {
    return tick_count;
}

void timer_sleep_ms(uint32_t ms) {
    uint32_t target = tick_count + ms;
    while (tick_count < target) {
        __asm__ volatile("hlt");
    }
}
