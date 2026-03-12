#include "isr.h"

static isr_handler_t handlers[256] = {0};

void isr_register_handler(uint8_t n, isr_handler_t handler) {
    handlers[n] = handler;
}

/* Called from isr_common in isr.s */
void isr_dispatch(registers_t *regs) {
    if (handlers[regs->int_no]) {
        handlers[regs->int_no](regs);
    }

    /* Send EOI to PIC for IRQs (int_no 32-47) */
    if (regs->int_no >= 32 && regs->int_no <= 47) {
        if (regs->int_no >= 40) {
            __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x20), "Nd"((uint16_t)0xA0));
        }
        __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x20), "Nd"((uint16_t)0x20));
    }

    /* CPU exceptions: halt */
    if (regs->int_no < 32) {
        while (1) { __asm__ volatile("cli; hlt"); }
    }
}
