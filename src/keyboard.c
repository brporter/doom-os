#include "keyboard.h"
#include "isr.h"
#include "doom/doomkeys.h"  /* Use canonical DOOM key codes */

static key_event_t key_buffer[KEY_BUFFER_SIZE];
static volatile int buf_head = 0;
static volatile int buf_tail = 0;
static int extended = 0;

/* Scancode set 1 → DOOM key. Returns 0 for unknown keys. */
static uint8_t scancode_to_doom(uint8_t scancode, int is_extended) {
    if (is_extended) {
        switch (scancode) {
            case 0x48: return KEY_UPARROW;
            case 0x50: return KEY_DOWNARROW;
            case 0x4B: return KEY_LEFTARROW;
            case 0x4D: return KEY_RIGHTARROW;
            case 0x1D: return KEY_FIRE;             /* Right Ctrl → FIRE */
            case 0x38: return KEY_STRAFE_R;         /* Right Alt → STRAFE */
            default: return 0;
        }
    }
    switch (scancode) {
        case 0x01: return KEY_ESCAPE;
        case 0x0E: return KEY_BACKSPACE;
        case 0x0F: return KEY_TAB;
        case 0x1C: return KEY_ENTER;
        case 0x1D: return KEY_FIRE;             /* Left Ctrl → FIRE */
        case 0x2A: return KEY_RSHIFT;           /* Left Shift → RUN */
        case 0x36: return KEY_RSHIFT;           /* Right Shift → RUN */
        case 0x38: return KEY_RALT;             /* Left Alt → STRAFE */
        case 0x39: return KEY_USE;              /* Space → USE */
        case 0x0C: return KEY_MINUS;
        case 0x0D: return KEY_EQUALS;

        /* F-keys */
        case 0x3B: return KEY_F1;
        case 0x3C: return KEY_F2;
        case 0x3D: return KEY_F3;
        case 0x3E: return KEY_F4;
        case 0x3F: return KEY_F5;
        case 0x40: return KEY_F6;
        case 0x41: return KEY_F7;
        case 0x42: return KEY_F8;
        case 0x43: return KEY_F9;
        case 0x44: return KEY_F10;
        case 0x57: return KEY_F11;
        case 0x58: return KEY_F12;

        /* Number keys 1-0 */
        case 0x02: return '1';
        case 0x03: return '2';
        case 0x04: return '3';
        case 0x05: return '4';
        case 0x06: return '5';
        case 0x07: return '6';
        case 0x08: return '7';
        case 0x09: return '8';
        case 0x0A: return '9';
        case 0x0B: return '0';

        /* Letters (DOOM uses lowercase) */
        case 0x10: return 'q';
        case 0x11: return 'w';
        case 0x12: return 'e';
        case 0x13: return 'r';
        case 0x14: return 't';
        case 0x15: return 'y';
        case 0x16: return 'u';
        case 0x17: return 'i';
        case 0x18: return 'o';
        case 0x19: return 'p';
        case 0x1E: return 'a';
        case 0x1F: return 's';
        case 0x20: return 'd';
        case 0x21: return 'f';
        case 0x22: return 'g';
        case 0x23: return 'h';
        case 0x24: return 'j';
        case 0x25: return 'k';
        case 0x26: return 'l';
        case 0x2C: return 'z';
        case 0x2D: return 'x';
        case 0x2E: return 'c';
        case 0x2F: return 'v';
        case 0x30: return 'b';
        case 0x31: return 'n';
        case 0x32: return 'm';

        default: return 0;
    }
}

static void keyboard_handler(registers_t *regs) {
    (void)regs;
    uint8_t scancode;
    __asm__ volatile("inb %1, %0" : "=a"(scancode) : "Nd"((uint16_t)0x60));

    if (scancode == 0xE0) {
        extended = 1;
        return;
    }

    uint8_t pressed = !(scancode & 0x80);
    scancode &= 0x7F;

    uint8_t doom_key = scancode_to_doom(scancode, extended);
    extended = 0;

    if (doom_key == 0) return;

    int next = (buf_head + 1) % KEY_BUFFER_SIZE;
    if (next != buf_tail) {
        key_buffer[buf_head].key = doom_key;
        key_buffer[buf_head].pressed = pressed;
        buf_head = next;
    }
}

void keyboard_init(void) {
    isr_register_handler(33, keyboard_handler);
}

int keyboard_get_event(key_event_t *event) {
    if (buf_tail == buf_head) return 0;
    *event = key_buffer[buf_tail];
    buf_tail = (buf_tail + 1) % KEY_BUFFER_SIZE;
    return 1;
}
