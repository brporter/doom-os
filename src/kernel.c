#include "kernel.h"
#include "gdt.h"
#include "idt.h"
#include "timer.h"
#include "keyboard.h"
#include "framebuffer.h"
#include "memory.h"
#include "ramdisk.h"
#include "doom/doomgeneric.h"

/* Serial port debug output (COM1 = 0x3F8) */
static void serial_init(void) {
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x00), "Nd"((uint16_t)0x3F9)); /* Disable interrupts */
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x80), "Nd"((uint16_t)0x3FB)); /* DLAB on */
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x01), "Nd"((uint16_t)0x3F8)); /* 115200 baud */
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x00), "Nd"((uint16_t)0x3F9));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0x03), "Nd"((uint16_t)0x3FB)); /* 8N1 */
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0xC7), "Nd"((uint16_t)0x3FA)); /* FIFO */
}

static void serial_putc(char c) {
    uint8_t status;
    do {
        __asm__ volatile("inb %1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FD));
    } while (!(status & 0x20));
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)c), "Nd"((uint16_t)0x3F8));
}

static void serial_puts(const char *s) {
    while (*s) { if (*s == '\n') serial_putc('\r'); serial_putc(*s++); }
}

static void serial_hex32(uint32_t val) {
    const char *hex = "0123456789ABCDEF";
    serial_puts("0x");
    for (int i = 28; i >= 0; i -= 4) serial_putc(hex[(val >> i) & 0xF]);
}

void kernel_main(uint32_t magic, multiboot_info_t *mbi) {
    serial_init();
    serial_puts("DOOM OS: kernel_main entered\n");
    serial_puts("  magic="); serial_hex32(magic); serial_puts("\n");
    serial_puts("  mbi="); serial_hex32((uint32_t)mbi); serial_puts("\n");
    serial_puts("  mbi->flags="); serial_hex32(mbi->flags); serial_puts("\n");

    serial_puts("GDT init...\n");
    gdt_init();
    serial_puts("Memory init...\n");
    memory_init();
    serial_puts("IDT init...\n");
    idt_init();
    serial_puts("Timer init...\n");
    timer_init();
    serial_puts("Keyboard init...\n");
    keyboard_init();

    serial_puts("FB init... flags bit12=");
    serial_hex32(mbi->flags & (1 << 12));
    serial_puts("\n");
    serial_puts("  fb_addr="); serial_hex32((uint32_t)mbi->framebuffer_addr); serial_puts("\n");
    serial_puts("  fb_width="); serial_hex32(mbi->framebuffer_width); serial_puts("\n");
    serial_puts("  fb_height="); serial_hex32(mbi->framebuffer_height); serial_puts("\n");
    serial_puts("  fb_bpp="); serial_hex32(mbi->framebuffer_bpp); serial_puts("\n");
    fb_init(mbi);
    serial_puts("FB init done\n");

    serial_puts("Ramdisk init... mods_count="); serial_hex32(mbi->mods_count); serial_puts("\n");
    if (mbi->mods_count > 0) {
        multiboot_module_t *mod = (multiboot_module_t *)mbi->mods_addr;
        serial_puts("  mod_start="); serial_hex32(mod->mod_start); serial_puts("\n");
        serial_puts("  mod_end="); serial_hex32(mod->mod_end); serial_puts("\n");
        serial_puts("  mod_size="); serial_hex32(mod->mod_end - mod->mod_start); serial_puts("\n");
    }
    ramdisk_init(mbi);

    serial_puts("Launching DOOM...\n");
    /* Launch DOOM */
    char *argv[] = { "doom", "-iwad", "doom1.wad", 0 };
    doomgeneric_Create(3, argv);
    serial_puts("DOOM returned (unexpected)\n");

    /* Never reached */
    while (1) {
        __asm__ volatile("hlt");
    }
}
